#include "Dugout.h"
#include "../Aether/Riverbank.h"
#include "../Character/ExplorerCrouch.h"
#include "GameFramework/PlayerInput.h"
#include "WetWood.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Landscape/LivingLandscape.h"
#endif
#include "../Hydrology/HullV1.h"
#include "../Camera/FreeGazeCamera.h"
#include "../Equipment/FieldCamera.h"
#include "../Character/ExplorerExpression.h"
#include "../Character/ExplorerGear.h"
#include "Components/SkeletalMeshComponent.h"
#include "../Spindrift.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "ProceduralMeshComponent.h"

namespace Driftwood
{
static FVector Point3(V a) { return FVector(a.x,a.y,a.z); }
static V Vec(FVector a) { return {a.X,a.Y,a.Z}; }
static bool Read(const Confluence::FWaterQuery& q,FGuid world,double now,Water& out)
{
    if (q.World!=world || q.ServerSeconds!=now || q.Body==Confluence::EBody::Outside) return false;
    out.bed=q.BedM;
    out.wind={q.WindMps.X,q.WindMps.Y,0.};
    if (q.Body==Confluence::EBody::Dry) return true;
    if (!q.Normal || !q.CombinedParticleMps || !q.SurfaceM || !q.Normal->IsNormalized() ||
        q.Normal->Z<=0. || !FMath::IsNearlyEqual(*q.SurfaceM-q.BedM,q.DepthM,1.e-5)) return false;
    out.wet=true;
    out.flow=Vec(*q.CombinedParticleMps);
    // 097 can report a coastal transport estimate plus wave residual.
    // Keep the supplied particle velocity when no split is available.
    if (q.SurfaceDriftEstimateMps && q.WaveOrbitalMps)
    {
        const FVector Combined=FVector(*q.SurfaceDriftEstimateMps,0.)+*q.WaveOrbitalMps;
        if (Combined.ContainsNaN() || !Combined.Equals(*q.CombinedParticleMps,1.e-6)) return false;
        out.flow=Vec(Combined);
    }
    out.surface=*q.SurfaceM;
    out.normal=Vec(*q.Normal);
    return true;
}
static void ResetView(ACharacter& rider)
{
    if (auto* pc=Cast<APlayerController>(rider.GetController()); pc && pc->IsLocalController())
    {
        if (auto* kit=rider.FindComponentByClass<UFieldCamera>()) kit->Interrupt();
        if (auto* gaze=UFreeGazeCamera::Find(pc)) gaze->Discontinuity();
    }
}
}

#include "OutletProbe.h"

ADugout::ADugout()
{
    bReplicates=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(30.f);
    PrimaryActorTick.bCanEverTick=true;
    Shell=CreateDefaultSubobject<UBoxComponent>(TEXT("Hull sweep"));
    SetRootComponent(Shell);
    Shell->InitBoxExtent({234.,47.,19.});
    Shell->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Shell->SetCollisionObjectType(ECC_WorldDynamic);
    Shell->SetCollisionResponseToAllChannels(ECR_Ignore);
    for (auto Channel:{ECC_WorldStatic,ECC_WorldDynamic,ECC_Pawn}) Shell->SetCollisionResponseToChannel(Channel,ECR_Block);
    Timber=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Cedar"));
    Timber->SetupAttachment(Shell);
    Oar[0]=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("First paddle"));
    Oar[1]=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Second paddle"));
    Sail=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Lug"));
    for (auto* Part:{Oar[0].Get(),Oar[1].Get(),Sail.Get()}) Part->SetupAttachment(Timber);
    for (auto* Part:{Timber.Get(),Oar[0].Get(),Oar[1].Get(),Sail.Get()})
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Timber->SetRelativeLocation({0,0,-19});
    Ripples=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Displaced water"));
    Ripples->SetupAttachment(Shell);
    Ripples->SetAbsolute(true,true,true);
    Ripples->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Ripples->SetCanEverAffectNavigation(false);
    Ripples->SetCastShadow(false);
}

void ADugout::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ADugout,Seats);
    DOREPLIFETIME(ADugout,Attitude);
    DOREPLIFETIME(ADugout,Raised);
    DOREPLIFETIME(ADugout,Sheet);
    DOREPLIFETIME(ADugout,Helm);
    DOREPLIFETIME(ADugout,Identity);
    DOREPLIFETIME(ADugout,CraftId);
    DOREPLIFETIME(ADugout,Wash);
}

void ADugout::BeginPlay()
{
    Super::BeginPlay();
    bReport=FParse::Param(FCommandLine::Get(),TEXT("DriftwoodProof"));
#if WITH_EDITOR
    bReport|=FParse::Param(FCommandLine::Get(),TEXT("DriftwoodReceipt"));
#endif
    if (GetNetMode()!=NM_DedicatedServer) RigGeometry();
    Form.emptyKg=FMath::Clamp(ShellKg,30.,80.);
    Form.crewKg=FMath::Clamp(RiderKg,45.,105.);
}

AIsland* ADugout::Island() const
{
    return Waterway.Get();
}

double ADugout::Clock() const
{
    const auto* State=GetWorld()->GetGameState();
    return State ? State->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
}

bool ADugout::Footing(FVector Point,ACharacter* Walker,FVector& Out,bool RequireDry,double* DepthM) const
{
    if (!Waterway.IsValid()) return false;
    const auto q=Confluence::At(*Waterway,Point);
    if (q.World!=Identity || q.Body==Confluence::EBody::Outside || q.DepthM>.26 || (RequireDry && q.Body!=Confluence::EBody::Dry) ||
        q.BedM*100.<Waterway->GetActorLocation().Z-32.) return false;
    FCollisionQueryParams Params;
    if (Walker) Params.AddIgnoredActor(Walker);
    FHitResult Hit;
    Point.Z=q.BedM*100.;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,85),Point-FVector(0,0,40),ECC_Visibility,Params)
        || Hit.ImpactNormal.Z<.87 || FMath::Abs(Hit.ImpactPoint.Z-Point.Z)>10.) return false;
    float Radius=43.f,Half=99.f;
    if (Walker) Walker->GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    Out=Hit.ImpactPoint+FVector(0.,0.,Half+6.);
    if (DepthM) *DepthM=q.DepthM;
    return !GetWorld()->OverlapBlockingTestByChannel(Out,FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(Radius,Half),Params);
}

// Query registered simple bodies, including per-instance WorldStatic timber.
// No tree pivots, site IDs or visual bounds are turned into new obstacles.
// The actor root already sweeps translation. Include the space swept by
// rotation, both riders and their oars, and only the rig that is raised.
namespace Driftwood
{
static bool Passage(const ADugout& Boat,const State& A,const State& B,int Crew,bool Lug,double Sheet,
                    const AActor* Boarder=nullptr,bool CheckHull=false,bool Report=false,double TrimChange=0.)
{
    FCollisionQueryParams Params(NAME_None,false,&Boat);
    if (Boarder) Params.AddIgnoredActor(Boarder);
    const double Turn=std::abs(std::remainder(B.yaw-A.yaw,2.*Pi));
    const double Angle=Turn+std::abs(B.trim-A.trim)+std::abs(B.heel-A.heel);
    if (!FMath::IsFinite(Angle+A.keel.length()+B.keel.length()+Sheet+TrimChange)) return false;
    const FQuat Flat=FRotator(0.,FMath::RadiansToDegrees(A.yaw),0.).Quaternion();
    const FQuat Tilt=FRotator(FMath::RadiansToDegrees(A.trim),FMath::RadiansToDegrees(A.yaw),
                              -FMath::RadiansToDegrees(A.heel)).Quaternion();
    auto Clear=[&](FVector Offset,FVector Extent,FQuat Basis,double Pad,bool Planar)
    {
        const FVector From=Point3(A.keel)*100.+Offset;
        const FVector To=Point3(B.keel)*100.+Offset;
        const auto Shape=FCollisionShape::MakeBox(Extent+FVector(Pad,Pad,Planar ? 0.:Pad));
        if (From.Equals(To,.0001))
            return !Boat.GetWorld()->OverlapBlockingTestByChannel(From,Basis,ECC_Pawn,Shape,Params);
        FHitResult Hit;
        if (!Boat.GetWorld()->SweepSingleByChannel(Hit,From,To,Basis,ECC_Pawn,Shape,Params)) return true;
#if WITH_EDITOR
        if (Report) UE_LOG(LogTemp,Display,TEXT("DRIFT obstruction part=%s component=%s item=%d initial=%d cm=%.2f"),
            Planar ? TEXT("shell"):(Extent.Z>100. ? TEXT("rig"):TEXT("crew")),
            *GetNameSafe(Hit.GetComponent()),Hit.Item,int(Hit.bStartPenetrating),Hit.Distance);
#endif
        return false;
    };
    // The root is level. Bound angular deviation by the arc of its corner.
    if ((CheckHull || Turn>1.e-8) && !Clear({0.,0.,19.},{234.,47.,19.},Flat,239.*Turn,true)) return false;
    if (!Crew) return true;
    // Lower blade contact is governed separately by the water and bed queries.
    // Body, T grip, shaft and lifted blade including a full side transfer.
    if (!Clear(Tilt.RotateVector({48.,0.,92.}),{110.+(Crew==2 ? 82.:0.),89.,68.},Tilt,304.*Angle,false)) return false;
    if (!Lug) return true;
    // The cedar lug rotates about its mast, 127 cm forward. During trim
    // cover the full motion of its 127 cm boom around that second pivot.
    const auto Rig=Tilt*FQuat(FVector::UpVector,Sheet);
    return Clear(Tilt.RotateVector({127.,0.,159.})+Rig.RotateVector({-62.,0.,0.}),
                 {65.,3.,148.},Rig,405.*Angle+128.*std::abs(TrimChange),false);
}
}

// Use the real upright capsule between both endpoints. A chest sphere
// can miss logs across the shins, and branches catching the rider's head.
// This is a clearance test only. It never positions the pawn for review.
static bool CrossingClear(const ADugout& Boat,const ACharacter* Walker,FVector Bank,FVector Bench)
{
    float Radius=43.f,Half=99.f;
    if (Walker) Walker->GetCapsuleComponent()->GetScaledCapsuleSize(Radius,Half);
    if (Bank.ContainsNaN() || Bench.ContainsNaN() || !(Radius>0.f && Half>=Radius) ||
        FVector::DistSquared2D(Bank,Bench)>245.*245.) return false;
    FCollisionQueryParams Params(NAME_None,false,&Boat);
    if (Walker) Params.AddIgnoredActor(Walker);
    const auto Shape=FCollisionShape::MakeCapsule(Radius,Half);
    // Sweep from the bank even on exit. This also checks the physical
    // standing space while approaching a dry edge from a sloping bench.
    return !Boat.GetWorld()->SweepTestByChannel(Bank,Bench,FQuat::Identity,ECC_Pawn,Shape,Params);
}

// Bound the launch survey and reject shallow or obstructed departures.
bool ADugout::Launch(AIsland& Water)
{
    if (!HasAuthority() || !Water.Ready || !Water.WorldId.IsValid()) return false;
    Identity=Water.WorldId;
    Waterway=&Water;
    TRACE_CPUPROFILER_EVENT_SCOPE(Driftwood_Survey);
#if WITH_EDITOR
    if (bReport && FParse::Param(FCommandLine::Get(),TEXT("Driftwood")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("DriftwoodFilm")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("DriftwoodOutlet")))
        Driftwood::OutletProbe(Water,Clock());
#endif
    const double SurveyStart=FPlatformTime::Seconds();
    const FVector Centre=Water.GetActorLocation();
    const auto Course=Water.TraceCreekCourse();
    const double Bearing=Course.IsEmpty()? 0.:(Course.Last()-Centre).Rotation().Yaw;
    // Ordinary walk: prefer a measured outlet and retain a coast fallback.
    // Preserve the fixed editor coast control and the strict outlet-only route.
    bool OutletOnly=false;
    bool SurveyStream=Course.Num()>1;
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("Driftwood")))
    {
        OutletOnly=FParse::Param(FCommandLine::Get(),TEXT("DriftwoodOutlet"));
        if (OutletOnly && !SurveyStream) return false;
        SurveyStream=OutletOnly;
    }
#endif
    constexpr double BackM[]={2.,4.,6.,0.,8.,10.,12.,15.,18.,-1.5};
    const int32 Stations=SurveyStream ? 2*int32(UE_ARRAY_COUNT(BackM)):0;
    const int32 Searches=Stations+(OutletOnly ? 0:52);
    for (int32 Attempt=0;Attempt<Searches;++Attempt)
    {
        const bool Channel=Attempt<Stations;
        const int32 Fan=Channel ? Attempt:Attempt-Stations;
        FVector Out,Along,Base;
        if (Channel)
        {
            Along=(Course.Last()-Course[FMath::Max(Course.Num()-9,0)]).GetSafeNormal2D();
            if (Along.IsNearlyZero()) continue;
            Out=FVector::CrossProduct(FVector::UpVector,Along)*(Fan%2 ? 1.:-1.);
            Base=Course.Last()-Along*(BackM[Fan/2]*100.);
        }
        else
        {
            Out=FRotator(0,Bearing+((Fan%2)?-1.:1.)*7.*((Fan+1)/2),0).Vector();
            Along=FVector::CrossProduct(FVector::UpVector,Out);
            double A=0,B=Water.Recipe.Radius*89.;
            for (int Step=0;Step<13;++Step)
            {
                const double Mid=(A+B)*.5;
                const auto q=Confluence::At(Water,Centre+Out*Mid);
                if (q.Body==Confluence::EBody::Coast && q.DepthM>.14) B=Mid;
                else A=Mid;
            }
            Base=Centre+Out*B;
        }
        constexpr double ShoreOffset[]={120.,85.,155.}, StreamOffset[]={0.,-45.,-90.,45.,90.,135.,180.};
        for (int K=0;K<(Channel && !OutletOnly ? int32(UE_ARRAY_COUNT(StreamOffset)):3);++K)
        {
            FVector P=Base+Out*(Channel ? StreamOffset[K]:ShoreOffset[K]);
            const auto q=Confluence::At(Water,P);
            if (q.World!=Identity || !q.SurfaceM || q.DepthM<.22 || q.DepthM>.85) continue;
            if (Channel && q.Body!=Confluence::EBody::Channel) continue;
            P.Z=(*q.SurfaceM-Form.draft())*100.;
            const FRotator Angle=(Channel ? Along:Along+.12*Out).Rotation();
            bool Clear=true;
            for (double X:{-210.,0.,210.,520.})
                for (double Y:{-46.,46.})
                {
                    const auto Corner=Confluence::At(Water,P+Angle.RotateVector({X,Y,0}));
                    if (Corner.World!=Identity || Corner.DepthM<.14) Clear=false;
                }
            if (!Clear || GetWorld()->OverlapBlockingTestByChannel(P+FVector(0,0,38),Angle.Quaternion(),
                    ECC_Pawn,FCollisionShape::MakeBox(FVector(238.,49.,40.)),FCollisionQueryParams(NAME_None,false,this))) continue;
            double Approach=0.;
            for (double Distance:{148.,172.,195.,215.,231.})
            {
                if (!Footing(P-Out*Distance,nullptr,Beach,true) || Beach.Z-P.Z>147.) continue;
                if (!CrossingClear(*this,nullptr,Beach,P+FVector(0.,0.,31.+99.))) continue;
                Approach=Distance;
                break;
            }
            if (!Approach) continue;
            Driftwood::State Here{};
            Here.keel=Driftwood::Vec(P*.01);
            Here.yaw=FMath::DegreesToRadians(Angle.Yaw);
            auto Ahead=Here;
            Ahead.keel=Ahead.keel+Driftwood::Vec(Angle.Vector())*2.8;
            if (!Driftwood::Passage(*this,Here,Ahead,1,false,0.,nullptr,true)) continue;
            if (Channel)
            {
                using namespace Confluence;
                Driftwood::Outlet::Station Station;
                Station.axis=Driftwood::Vec(Along);
                int Inland=0;
                HullV1::FColumn Columns[Driftwood::Contacts]{};
                HullV1::FBatch Batch;
                for (int I=0;I<Driftwood::Contacts;++I)
                    Columns[I]={P+Angle.RotateVector(Driftwood::Point3(Form.station(I))*100.),Form.freeHeight};
                if (!HullV1::Sample(Water,Identity,Columns,Batch)) continue;
                for (int I=0;I<Driftwood::Contacts;++I)
                {
                    const auto& Cell=Batch.Points[I].Water;
                    Driftwood::Water Sample;
                    if (!Driftwood::Read(Cell,Identity,q.ServerSeconds,Sample) || !Cell.SurfaceDriftEstimateMps) break;
                    Inland+=Cell.Body==Confluence::EBody::Channel;
                    const auto Flow=Driftwood::Vec(FVector(*Cell.SurfaceDriftEstimateMps,0.));
                    if (!Station.sample(Sample,&Flow)) break;
                }
                if (!Station.usable() || !Inland) continue;
#if WITH_EDITOR
                OutletRun.axis=Station.axis;
#endif
                UE_LOG(LogTemp,Display,TEXT("DRIFT outlet centre=channel probes=%d channel=%d coast=%d downstream_mps=%.4f"),
                    Station.flow,Inland,Station.flow-Inland,Station.current.dot(Station.axis)/Station.flow);
            }
            Origin=P;
            LastLanding=Beach;
            CraftId=FGuid::NewGuid();
            InitialHeading=FMath::DegreesToRadians(Angle.Yaw);
            Sim.keel=Driftwood::Vec(P*.01);
            Sim.yaw=InitialHeading;
            SetActorLocationAndRotation(P+FVector(0,0,19),Angle);
#if WITH_EDITOR
            if (bReport)
            {
                if (!FParse::Param(FCommandLine::Get(),TEXT("Driftwood")))
                    UE_LOG(LogTemp,Display,TEXT("DRIFT walk id=%s world=%s channel=%d bank_cm=%.1f,%.1f,%.1f"),
                        *CraftId.ToString(),*Identity.ToString(),int(Channel),Beach.X,Beach.Y,Beach.Z);
                // Read-only sweep of the actual root against this bank.
                // It does not move the player or manufacture an obstacle.
                FHitResult Contact;
                const FVector Start=GetActorLocation();
                const FVector End(Beach.X,Beach.Y,Start.Z);
                const bool Blocked=GetWorld()->SweepSingleByChannel(Contact,Start,End,Angle.Quaternion(),
                    Shell->GetCollisionObjectType(),FCollisionShape::MakeBox(Shell->GetScaledBoxExtent()),
                    FCollisionQueryParams(NAME_None,false,this),FCollisionResponseParams(Shell->GetCollisionResponseToChannels()));
                UE_LOG(LogTemp,Display,TEXT("DRIFT bank blocked=%d initial=%d distance_cm=%.2f normal_z=%.3f"),
                    int(Blocked),int(Contact.bStartPenetrating),Contact.Distance,Contact.ImpactNormal.Z);
            }
#endif
            UE_LOG(LogTemp,Display,TEXT("DRIFT launch depth=%.3f approach_cm=%.1f course=%d rays=%d survey_ms=%.3f"),q.DepthM,Approach,Course.Num(),Attempt+1,1000.*(FPlatformTime::Seconds()-SurveyStart));
            return true;
        }
    }
    return false;
}

bool ADugout::Arrive(ACharacter& Walker)
{
    if (!HasAuthority() || !Walker.GetController()) return false;
    const FVector X=GetActorForwardVector();
    const FVector Shoreward=(Beach-Origin).GetSafeNormal2D();
    // A second arrival needs clear footing beside the first pawn while
    // staying in boarding range. The landing itself may be near its limit.
    for (double Approach:{0.,18.,36.,54.})
    for (double Offset:{0.,106.,-106.,94.,-94.,155.,-155.})
    {
        FVector P;
        if (!Footing(Beach+X*Offset-Shoreward*Approach,&Walker,P) ||
            FVector::DistSquared2D(Origin,P)>242.*242.) continue;
        const FRotator Yaw(0.,(Origin-P).Rotation().Yaw,0.);
        if (!Walker.TeleportTo(P,Yaw,false,true)) continue;
        Walker.GetCharacterMovement()->StopMovementImmediately();
        Walker.GetController()->SetControlRotation(FRotator(-17.,Yaw.Yaw,0.));
        return true;
    }
    return false;
}

int32 ADugout::SeatOf(const ACharacter* Walker) const
{
    for (int32 I=0;Walker && I<2;++I) if (Walker==Seats[I].Rider) return I;
    return INDEX_NONE;
}

bool ADugout::CanBoard(const ACharacter* Walker) const
{
    if (!IsValid(Walker) || ExplorerCrouch::Lowered(Walker) || !Walker->GetActorEnableCollision() || Walker->GetAttachParentActor() || Crew()>=2 ||
        Walker->GetCharacterMovement()->MovementMode!=MOVE_Walking ||
        !Walker->GetCharacterMovement()->IsMovingOnGround() ||
        FVector::DistSquared2D(GetActorLocation(),Walker->GetActorLocation())>245.*245. ||
        FMath::Abs(GetActorLocation().Z-Walker->GetActorLocation().Z)>138. ||
        Sim.velocity.length()>1.25 || FMath::Abs(Attitude.X)>.25) return false;
    if (const auto* PC=Cast<AHorizonController>(Walker->GetController()); PC && (PC->GrappleInHand() || PC->IsRefittingReel())) return false;
    if (const auto* Kit=Walker->FindComponentByClass<UFieldCamera>(); Kit && (Kit->CameraPhase()!=0 || Kit->ConsumesInspect())) return false;
    if (HasAuthority() && !Driftwood::Passage(*this,Sim,Sim,Crew()+1,Raised,Sheet,Walker)) return false;
    if (const auto* Pose=Walker->FindComponentByClass<UExplorerExpression>();
        Pose && Pose->Expression.Gesture!=EExplorerGesture::Idle) return false;
    const double SeatX=Crew() ? (Seats[0].Rider ? 82.:-82.):0.;
    const double Height=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Bench=GetActorLocation()+SeatX*GetActorForwardVector()+FVector(0.,0.,12.+Height);
    return CrossingClear(*this,Walker,Walker->GetActorLocation(),Bench);
}

void ADugout::Unseat(ACharacter& Walker)
{
    if (Walker.GetAttachParentActor()==this) Walker.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Walker.SetActorRotation(FRotator(0,Walker.GetActorRotation().Yaw,0));
    // Down and the other arrows are movement keys on foot. Recovery
    // can interrupt a held reverse stroke far from its planned release.
    if (auto* Driver=Cast<APlayerController>(Walker.GetController());
        Driver && Driver->IsLocalController() && Driver->PlayerInput)
        Driver->PlayerInput->FlushPressedKeys();
    Walker.ConsumeMovementInputVector();
    Walker.SetActorEnableCollision(true);
    Walker.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Walker.GetCharacterMovement()->StopMovementImmediately();
    Driftwood::ResetView(Walker);
}

void ADugout::FitCrew()
{
    for (int32 I=0;I<2;++I)
    {
        ACharacter* Walker=Seats[I].Rider;
        if (auto* Old=Attached[I].Get(); Old && Walker!=Old) Unseat(*Old);
        if (!IsValid(Walker)) { Attached[I].Reset(); continue; }
        if (Attached[I]!=Walker || Walker->GetAttachParentActor()!=this)
        {
            Walker->GetCharacterMovement()->StopMovementImmediately();
            Walker->GetCharacterMovement()->DisableMovement();
            Walker->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
            Walker->SetActorEnableCollision(false);
            if (!Walker->AttachToActor(this,FAttachmentTransformRules::KeepWorldTransform))
            {
                Unseat(*Walker);
                if (HasAuthority()) { Seats[I]={}; Drivers[I].Reset(); }
                continue;
            }
            Attached[I]=Walker;
            Driftwood::ResetView(*Walker);
        }
        // Free Gaze already subtracts the seated eye drop. Keep the
        // vertical capsule feet at the bench, exactly as in ground sitting.
        const double Height=Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        Walker->GetRootComponent()->SetRelativeLocationAndRotation(
            FVector(Stroke(I,Clock()).seat*100.,0.,12.+Height),FRotator::ZeroRotator);
    }
}

bool ADugout::ShoreExit(ACharacter& Rider,FVector& Safe) const
{
    if (SeatOf(&Rider)==INDEX_NONE || Rider.GetAttachParentActor()!=this || Sim.velocity.length()>.85) return false;
    const FVector Bench=Rider.GetActorLocation();
    const FVector Right=GetActorRightVector();
    // Keep the original landing in the same search. Prefer a shorter
    // dry step over a long hop or an unnecessarily wet exit. If there
    // is no dry foothold, take the shallowest supported one.
    bool Found=false;
    double BestDepth=1.,BestRange=246.;
    auto Consider=[&](FVector P,bool Dry)
    {
        const double Distance=FVector::Dist2D(P,Bench);
        if (Distance>245. || (Found && BestDepth==0. && Distance>=BestRange)) return;
        FVector Candidate;
        double Depth=0.;
        if (!Footing(P,&Rider,Candidate,Dry,&Depth) || !FMath::IsFinite(Depth) || Depth<0. ||
            Depth>BestDepth || (Depth==BestDepth && Distance>=BestRange)) return;
        if (!CrossingClear(*this,&Rider,Candidate,Bench)) return;
        Safe=Candidate;
        Found=true;
        BestDepth=Depth;
        BestRange=Distance;
    };
    Consider(Beach,true);
    for (double Reach:{110.,155.,209.})
    {
        if (Found && BestDepth==0. && Reach>=BestRange) break;
        for (double Side:{1.,-1.}) Consider(Bench+Right*(Reach*Side),false);
    }
    return Found;
}

bool ADugout::Disembark(int32 Index,bool Emergency)
{
    ACharacter* Walker=Seats[Index].Rider;
    FVector Safe;
    if (IsValid(Walker))
    {
        bool Found=!Emergency && ShoreExit(*Walker,Safe);
        if (Emergency)
        {
            for (double Shift:{0.,-105.,105.})
                if (Footing(Beach+GetActorForwardVector()*Shift,Walker,Safe)) { Found=true; break; }
            for (int J=0;!Found && J<8 && Waterway.IsValid();++J) Found=Waterway->Landing(Safe,J);
        }
        if (!Found) return false;
        Unseat(*Walker);
        Walker->SetActorLocation(Safe,false,nullptr,ETeleportType::TeleportPhysics);
        Walker->ForceNetUpdate();
        if (Emergency) LastLanding.Reset();
        else LastLanding=Safe;
    }
    Reading={};
    Seats[Index]={};
    Drivers[Index].Reset();
    Attached[Index].Reset();
    if (!Crew()) { Raised=false; Helm=0.; }
    FitCrew();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("DRIFT leave seat=%d recovery=%d remaining=%d"),Index,Emergency,Crew());
    return true;
}

// The crossover reaches farther forward than a pull. Enclose the complete
// exchange on either bench, including the shaft and hand change. The root
// sweep only covers timber. Ignore the canoe and its own seated characters.
static bool ExchangeClear(const ADugout& Boat,double Station,
                          const Driftwood::State& A,const Driftwood::State& B)
{
    if (!FMath::IsFinite(A.trim+A.heel+A.yaw+B.trim+B.heel+B.yaw+A.keel.length()+B.keel.length())) return false;
    const FQuat Facing=FRotator(FMath::RadiansToDegrees(A.trim),FMath::RadiansToDegrees(A.yaw),
                                -FMath::RadiansToDegrees(A.heel)).Quaternion();
    const double Extra=Station==0. ? 3.:0.;
    const FVector Centre=Facing.RotateVector(FVector(Station*100.+71.+Extra,0.,80.));
    const FVector Start=Driftwood::Point3(A.keel)*100.+Centre;
    const FVector End=Driftwood::Point3(B.keel)*100.+Centre;
    // Every corner is within 285 cm of the keel. Bound the angular motion
    // between the two substep states, accounting for the signed yaw wrap.
    const double Turn=std::abs(std::remainder(B.yaw-A.yaw,2.*Driftwood::Pi));
    const double Pad=285.*(Turn+std::abs(B.trim-A.trim)+std::abs(B.heel-A.heel));
    const auto Shape=FCollisionShape::MakeBox(FVector(75.+Extra,86.,64.)+FVector(Pad));
    const FCollisionQueryParams Params(NAME_None,false,&Boat);
    if (Start.Equals(End,.001))
        return !Boat.GetWorld()->OverlapBlockingTestByChannel(Start,Facing,ECC_Pawn,Shape,Params);
    return !Boat.GetWorld()->SweepTestByChannel(Start,End,Facing,ECC_Pawn,Shape,Params);
}

bool ADugout::SoloBow(const ACharacter& Walker,FVector& Socket)const
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !IsValid(Walker.GetController()) ||
        !Walker.IsLocallyControlled() || !Waterway.IsValid() || !Waterway->Ready ||
        Identity!=Waterway->WorldId || !CraftId.IsValid() || Crew()!=1) return false;
    const int32 I=SeatOf(&Walker);
    if (I==INDEX_NONE || Drivers[I].Get()!=Walker.GetController() || Attached[I].Get()!=&Walker ||
        Walker.GetAttachParentActor()!=this || !IsValid(Timber.Get()) || !Timber->IsRegistered()) return false;
    // Follow the actual heeling hull. Do not move the actor or any rider.
    Socket=Timber->GetComponentTransform().TransformPosition(FVector(155.,0.,65.));
    if (Socket.ContainsNaN()) return false;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(BowLamp),false,this);
    Q.AddIgnoredActor(&Walker);
    return !GetWorld()->LineTraceTestByChannel(Walker.GetPawnViewLocation(),Socket,ECC_Visibility,Q);
}

bool ADugout::Act(ACharacter& Walker,EDriftwoodAction Key)
{
    if (!HasAuthority() || !IsValid(Walker.GetController()) || !Waterway.IsValid() ||
        Identity!=Waterway->WorldId || !Waterway->Ready) return false;
    int32 I=SeatOf(&Walker);
    if (I==INDEX_NONE)
    {
        if (Key!=EDriftwoodAction::BoardOrLeave || !CanBoard(&Walker) || !Walker.GetActorEnableCollision() ||
            Walker.GetCharacterMovement()->MovementMode!=MOVE_Walking) return false;
        // Occupants always receive the next ordinary actor tick.
        if (GetActorTickInterval()>0.f) SetActorTickInterval(0.f);
        I=Seats[0].Rider ? 1:0;
        Reading={};
        ++Roster;
        Drivers[I]=Walker.GetController();
        Seats[I].Rider=&Walker;
        Seats[I].Side=Seats[I].PreviousSide=I ? -1:1;
        FitCrew();
        if (SeatOf(&Walker)!=I) return false;
        ForceNetUpdate();
        UE_LOG(LogTemp,Display,TEXT("DRIFT board seat=%d count=%d attached=%d"),I,Crew(),Walker.GetAttachParentActor()==this);
        return true;
    }
    if (Drivers[I]!=Walker.GetController()) return false;
    if (Key==EDriftwoodAction::BoardOrLeave || Key==EDriftwoodAction::Recover)
        return Disembark(I,Key==EDriftwoodAction::Recover);
    if (Key>=EDriftwoodAction::Hoist)
    {
        if (I!=0 && Seats[0].Rider) return false;
        switch(Key)
        {
        case EDriftwoodAction::Hoist:
            // The real blade crosses the mast on a dry side transfer. Do
            // not set the rig over either rider while the oar is crossing.
            if (!Raised && (Stroke(0,Clock()).changing() || Stroke(1,Clock()).changing())) return false;
            if (!Raised && !Driftwood::Passage(*this,Sim,Sim,Crew(),true,Sheet)) return false;
            Raised=!Raised;
            break;
        case EDriftwoodAction::TrimLeft:
        case EDriftwoodAction::TrimRight:
        {
            const double Next=FMath::Clamp(Sheet+(Key==EDriftwoodAction::TrimLeft ? -.15:.15),-1.48,1.48);
            if (Raised && !Driftwood::Passage(*this,Sim,Sim,Crew(),true,Sheet,nullptr,false,false,Next-Sheet)) return false;
            Sheet=Next;
            break;
        }
        case EDriftwoodAction::HelmLeft: Helm=FMath::Max(-.55,Helm-.12); break;
        case EDriftwoodAction::HelmRight: Helm=FMath::Min(.55,Helm+.12); break;
        case EDriftwoodAction::Centre: Helm=0.; break;
        default:return false;
        }
    }
    else
    {
        auto& Seat=Seats[I];
        const auto Old=Stroke(I,Clock());
        if (Old.active()) return false;
        const int NextSide=Key==EDriftwoodAction::Brace ? Seat.Side:
            (Key==EDriftwoodAction::Port || Key==EDriftwoodAction::BackPort ? -1:1);
        if (NextSide!=Seat.Side && (Raised || !ExchangeClear(*this,Old.seat,Sim,Sim))) return false;
        Seat.Start=Clock();
        Seat.PreviousSide=Seat.Side;
        Seat.Side=NextSide;
        Seat.Direction=Key==EDriftwoodAction::Brace ? 0:(Key>=EDriftwoodAction::BackPort ? -1:1);
        ++StrokeCount;
    }
    ForceNetUpdate();
    return true;
}

void ADugout::Balance(ACharacter& Walker,int32 Forward,int32 Right)
{
    const int32 I=SeatOf(&Walker);
    if (!HasAuthority() || I<0 || Drivers[I]!=Walker.GetController() || !Waterway.IsValid() ||
        !Waterway->Ready || Identity!=Waterway->WorldId || Forward< -1 || Forward>1 || Right< -1 || Right>1) return;
    const double Now=Clock();
    if ((Forward || Right) && Now-LastBalance[I]<.04) return;
    LastBalance[I]=Now;
    auto& Seat=Seats[I];
    const auto Target=FVector2D(Forward,Right).GetSafeNormal();
    if (Seat.ShiftTarget==Target) return;
    Seat.ShiftFrom=Seat.Weight(Now);
    Seat.ShiftTarget=Target;
    Seat.ShiftAt=Now;
    if (bReport) UE_LOG(LogTemp,Display,TEXT("DRIFT balance seat=%d forward=%d right=%d"),I,Forward,Right);
    ForceNetUpdate();
}

Driftwood::Stroke ADugout::Stroke(int32 Index,double Now) const
{
    const auto& Seat=Seats[Index];
    const auto Shift=Seat.Weight(Now);
    return {Seat.Rider ? Now-Seat.Start:-1.,Crew()==2 ? (Index ? .82:-.82):0.,
            Seat.Side,Seat.Direction,Seat.PreviousSide,IsValid(Seat.Rider),Shift.X,Shift.Y};
}

void ADugout::Recover()
{
    Reading={};
    RimStamp=-1.;
    ++Rescues;
    for (int I=0;I<2;++I) if (Seats[I].Rider) Disembark(I,true);
    for (auto& Code:Wash) Code=0;
    NextWash=Clock()+Driftwood::WetWood::Seconds;
    Sim={};
    Sim.keel=Driftwood::Vec(Origin*.01);
    Sim.yaw=InitialHeading;
    Previous=-1.;
    Raised=false;
    Attitude=FVector2D::ZeroVector;
    SetActorLocationAndRotation(Origin+FVector(0,0,19),FRotator(0,FMath::RadiansToDegrees(InitialHeading),0));
    UE_LOG(LogTemp,Warning,TEXT("DRIFT rescue"));
}

void ADugout::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bReport && WakeFrames)
        UE_LOG(LogTemp,Display,TEXT("DRIFT ripples frames=%d entry=%d exit=%d shed=%d peak=%d lap=%d"),
            WakeFrames,Foam.entries,Foam.exits,Foam.sheds,PeakCrest,EdgeFrames);
    if (TimedCalls) UE_LOG(LogTemp,Display,TEXT("DRIFT physics samples=%d mean_us=%.2f max_us=%.2f"),
        TimedCalls,AccumulatedUs/TimedCalls,SlowestUs);
    for (auto& Pair:Attached) if (auto* Walker=Pair.Get()) Unseat(*Walker);
    Super::EndPlay(Reason);
}

bool ADugout::Integrate(float DeltaSeconds)
{
    using namespace Driftwood;
    TRACE_CPUPROFILER_EVENT_SCOPE(Driftwood_Advection);
    const double Now=Clock();
    Reading={};
    const double Dt=Previous<0. ? DeltaSeconds:Now-Previous;
    Previous=Now;
    if (!FMath::IsFinite(Dt) || Dt<0.) return false;
    if (!Dt || Dt>.25) return true; // discard the old set after a stall
    Form.count=Crew();
    Water Points[Contacts]{},Blades[2]{};
    static_assert(Contacts+2<=Confluence::HullV1::Limit);
    Confluence::HullV1::FColumn Columns[Contacts+2];
    Confluence::HullV1::FBatch Batch;
    int Total=Contacts, BladeIndex[2]={-1,-1};
    for (int I=0;I<Contacts;++I)
    {
        const auto Offset=Form.station(I);
        const auto P=Sim.keel+Offset.yaw(Sim.yaw);
        Columns[I]={Point3(P)*100.,lines(I,1).rise()};
        Columns[I].BottomWorldCm.Z=(Sim.bottom(Offset)+Offset.z)*100.;
    }

    Driftwood::Stroke Strokes[2];
    for (int I=0;I<2;++I)
    {
        Driftwood::Stroke Sample;
        if (Stroke(I,Now).contact(Dt,Sample))
        {
            const auto Blade=Sample.blade();
            FVector P=Point3(Sim.keel+Blade.yaw(Sim.yaw))*100.;
            const double Rise=Driftwood::Stroke::risePerMetre(Sim,Sample.shaft());
            if (Rise<.1) continue;
            P.Z=(Sim.bottom(Blade)+Blade.z-.2*Rise)*100.;
            BladeIndex[I]=Total;
            Columns[Total++]={P,.40*Rise};
        }
    }
    if (!Confluence::HullV1::Sample(*Waterway,Identity,MakeArrayView(Columns,Total),Batch)) return false;
    for (int I=0;I<Contacts;++I) if (!Read(Batch.Points[I].Water,Identity,Now,Points[I])) return false;
    for (int I=0;I<2;++I)
        if (BladeIndex[I]>=0 && !Read(Batch.Points[BladeIndex[I]].Water,Identity,Now,Blades[I])) return false;
    const int Steps=FMath::Clamp(FMath::CeilToInt(Dt*120.),1,30);
    const double Step=Dt/Steps;
    const auto Before=Sim;
    double Assist=0.;
    if (Waterway->RiverLight && GetNetMode()==NM_Standalone && HasAuthority())
        Assist=FirstLight::Stern(*Waterway.Get(),*this,Now,Dt,Driftwood::intake(Points));
    V Impulse{};
    double PressureNs[2]{};
    for (int J=0;J<Steps;++J)
    {
        for (int I=0;I<2;++I) Strokes[I]=Stroke(I,Now-Dt+(J+.5)*Step);
        const auto Start=Sim;
        const double Powered=FMath::Min(Assist,Step);
        Assist-=Powered;
        Last=advance(Sim,Form,Points,Strokes,Blades,{Raised,Sheet,Helm},Step,Powered);
        for (int I=0;I<2;++I)
        {
            PressureNs[I]+=Last.pressureN[I]*Step;
            const auto& Move=Strokes[I];
            if (!Move.changing() || ExchangeClear(*this,Move.seat,Start,Sim)) continue;
            // Obstruction during the dry transfer cancels the pending pull.
            // An existing stroke from the other seat continues unchanged.
            Seats[I].Side=Seats[I].PreviousSide;
            Seats[I].Start=-10.;
            ForceNetUpdate();
            if (bReport) UE_LOG(LogTemp,Display,TEXT("DRIFT transfer blocked seat=%d"),I);
        }
        Impulse=Impulse+Last.reactionNs;
        if (!Crew())
        {
            // Moor in place while empty. Heave and free angles still follow the water.
            Sim.keel.x=Before.keel.x; Sim.keel.y=Before.keel.y; Sim.yaw=Before.yaw;
            Sim.velocity.x=Sim.velocity.y=Sim.rates.z=0.;
        }
    }
    Last.reactionNs=Impulse;
    if (Point3(Sim.keel).ContainsNaN() || Point3(Sim.rates).ContainsNaN() || Point3(Sim.velocity).ContainsNaN() ||
        !FMath::IsFinite(Sim.heel+Sim.trim+Sim.yaw) || FMath::Abs(Sim.heel)>.53 ||
        FMath::Abs(Sim.trim)>.35 || Sim.velocity.length()>9. ||
        (FMath::Abs(Sim.keel.z-Points[0].surface)>1.25 && Points[0].wet)) return false;
    if (Crew() && !Passage(*this,Before,Sim,Crew(),Raised,Sheet,nullptr,false,bReport && Now>=NextReport))
    {
        // Preserve the existing root's swept sliding when the turn alone
        // would clip a bank. Losing clearance never teleports the crew.
        Sim.yaw=Before.yaw;
        Sim.rates.z=0.;
        if (!Passage(*this,Before,Sim,Crew(),Raised,Sheet))
        {
            Sim.keel.x=Before.keel.x;
            Sim.keel.y=Before.keel.y;
            Sim.velocity.x=Sim.velocity.y=0.;
            if (!Passage(*this,Before,Sim,Crew(),Raised,Sheet))
            {
                Sim=Before;
                Sim.velocity={};
                Sim.rates={};
            }
        }
        ++Hits;
    }
    const FVector Destination=Point3(Sim.keel)*100.+FVector(0,0,19);
    if (FVector::Dist2D(Destination,Waterway->GetActorLocation())>Waterway->Recipe.Radius*93.) return false;
    const FRotator Heading(0,FMath::RadiansToDegrees(Sim.yaw),0);
    // Rotation isn't swept by MoveComponent. Reject obstructed end poses too.
    FCollisionQueryParams Params(NAME_None,false,this);
    if (FMath::Abs(Sim.yaw-Before.yaw)>1.e-8 &&
        GetWorld()->OverlapBlockingTestByChannel(Destination,Heading.Quaternion(),ECC_Pawn,
         FCollisionShape::MakeBox(Shell->GetScaledBoxExtent()),Params))
    {
        Sim.yaw=Before.yaw;
        Sim.rates.z=0.;
    }
    FHitResult Hit;
    SetActorLocationAndRotation(Destination,FRotator(0,FMath::RadiansToDegrees(Sim.yaw),0),true,&Hit);
    if (Hit.bBlockingHit)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Only the actual movement sweep can report hull contact. Clearance
        // probes for swing, boarding, crew or sail are never evidence of it.
        if (bReport && Crew() && CraftId.IsValid() && Identity==Waterway->WorldId && Hit.Item>=0)
            if (const auto* Forest=GetWorld()->GetSubsystem<ULivingLandscape>())
                Forest->ObserveFallenHit(*Waterway.Get(),Hit,CraftId);
#endif
        ++Hits;
        const V N=Vec(Hit.Normal);
        Sim.velocity=Sim.velocity-N*std::min(0.,Sim.velocity.dot(N));
        Sim.keel=Vec((GetActorLocation()-FVector(0,0,19))*.01);
    }
    Attitude={Sim.heel,Sim.trim};
    if (Now>=NextSpray && GetNetMode()!=NM_DedicatedServer && Crew())
    {
        NextSpray=Now+.09;
        if (auto* Spray=Waterway->FindComponentByClass<USpindrift>())
        {
            for (int I=0;I<2;++I)
            {
                if (BladeIndex[I]<0 || Batch.Points[BladeIndex[I]].ImmersedM<.025) continue;
                FVector Contact=Columns[BladeIndex[I]].BottomWorldCm;
                Contact.Z=100.*Blades[I].surface;
                // Opposing pulls can cancel at the hull. Each blade still
                // sheds its own spray, including a brace in flowing water.
                const double MeanN=PressureNs[I]/Dt;
                if (FMath::Abs(MeanN)<1.) continue;
                Spray->ScatterFoot(Contact,GetActorForwardVector()*(MeanN<0. ? -1.:1.),0.,
                    FMath::Min(1.,FMath::Abs(MeanN)/75.),true);
            }
            for (int I=Contacts-4;I<Contacts-2;++I)
            {
                const double Slip=(Sim.velocity-Points[I].flow).length();
                if (Slip<.48 || Batch.Points[I].ImmersedM<=0.) continue;
                FVector Contact=Columns[I].BottomWorldCm+GetActorRightVector()*(I%2 ? 14.:-14.);
                Contact.Z=100.*Points[I].surface;
                Spray->ScatterFoot(Contact,GetActorForwardVector(),0.,FMath::Min(.7,Slip*.27),true);
            }
        }
    }
    // The actor's ordinary relevancy and delta replication apply. Cap
    // updates independently of motion and never force a network wakeup.
    static_assert(UE_ARRAY_COUNT(Wash)==Contacts);
    if (GetNetMode()==NM_Standalone && Crew() && FApp::CanEverRender())
    {
        static_assert(UE_ARRAY_COUNT(RimCm)==Contacts);
        for (int I=0;I<Contacts;++I)
            RimCm[I]=Points[I].wet ? (Points[I].surface-Sim.keel.z)*100.:-1000.;
        RimStamp=Now;
    }
    if (Now>=NextWash)
    {
        NextWash=Now+WetWood::Seconds;
        for (int I=0;I<Contacts;++I)
            Wash[I]=WetWood::pack(Points[I].wet,Points[I].surface-Sim.keel.z);
    }
#if WITH_EDITOR
    if (bReport && Crew()==1 && OutletRun.axis.dot(OutletRun.axis)>.99)
    {
        int Measured=0;
        V Transport{},Particle{};
        for (int I=0;I<Contacts;++I)
        {
            const auto& Cell=Batch.Points[I].Water;
            Particle=Particle+Points[I].flow*(1./Contacts);
            if (!Cell.SurfaceDriftEstimateMps) continue;
            ++Measured;
            Transport=Transport+Vec(FVector(*Cell.SurfaceDriftEstimateMps,0.))*(1./Contacts);
        }
        OutletRun.record(Dt,Transport,Particle,Measured);
    }
#endif
    Reading.Craft=CraftId;
    Reading.World=Identity;
    Reading.Digest=Waterway->Digest;
    Reading.Revision=Waterway->AuthoredRevision;
    Reading.Seconds=Now;
    Reading.LocalMetres=Sim;
    Reading.LocalMetres.keel=Sim.keel-Vec(Waterway->GetActorLocation()*.01);
    Reading.Rig={Raised,Sheet,Helm};
    Reading.LoadedKg=Form.mass();
    Reading.DisplacedM3=Last.volume;
    Reading.OccupiedMask=(Seats[0].Rider ? 1:0)|(Seats[1].Rider ? 2:0);
    for (const auto& Point:Points)
    {
        Reading.TrueWindMps=Reading.TrueWindMps+Point.wind*(1./Contacts);
        if (!Point.wet) continue;
        Reading.SurfaceParticleMps=Reading.SurfaceParticleMps+Point.flow;
        ++Reading.WetSamples;
    }
    if (Reading.WetSamples)
        Reading.SurfaceParticleMps=Reading.SurfaceParticleMps*(1./Reading.WetSamples);
    if (bReport && Now>=NextReport)
    {
        NextReport=Now+.25;
        double Mid=0.;
        int MidWet=0;
        for (int I=4;I<8;++I) if (Points[I].wet)
        {
            Mid+=(Points[I].surface-Sim.keel.z)*.25;
            ++MidWet;
        }
        UE_LOG(LogTemp,Display,TEXT("DRIFT load t=%.3f n=%d draft_m=%.5f mid_wet=%d still_m=%.5f cg_x=%.5f cg_y=%.5f lean=%.3f reach=%.3f samples=%d"),
            Now,Crew(),MidWet==4 ? Mid:0.,MidWet,Form.draft(),Last.weightShift.x,Last.weightShift.y,Strokes[0].lean,Strokes[0].reach,Total);
#if WITH_EDITOR
        if (Crew() && FParse::Param(FCommandLine::Get(),TEXT("DriftwoodReceipt")))
        {
            V Drift{};
            int32 Known=0;
            for (int32 N=0;N<Contacts;++N)
            {
                const auto& Q=Batch.Points[N].Water;
                if (!Q.SurfaceDriftEstimateMps) continue;
                Drift=Drift+Vec(FVector(*Q.SurfaceDriftEstimateMps,0.))*(1./Contacts);
                ++Known;
            }
            // A signed projection only exists with a surveyed downstream axis
            // and complete transport coverage. Partial sums are not currents.
            const auto Axis=OutletRun.axis;
            const bool Signed=Known==Contacts && Axis.dot(Axis)>.99;
            UE_LOG(LogTemp,Display,TEXT("DRIFT travel id=%s t=%.3f signed=%d measured=%d drift=%.4f particle=%.4f range=%.3f wet=%d draft=%.5f lap=%d in=%d out=%d shed=%d"),
                *CraftId.ToString(),Now,int(Signed),Known,Signed ? Drift.dot(Axis):0.,
                Signed ? Reading.SurfaceParticleMps.dot(Axis):0.,FVector::Dist2D(Origin,GetActorLocation())*.01,
                MidWet,MidWet==4 ? Mid:0.,EdgeFrames,Foam.entries,Foam.exits,Foam.sheds);
        }
#endif
        const auto& LocalWater=Batch.Points[0].Water;
        if (LocalWater.SurfaceDriftEstimateMps && LocalWater.WaveOrbitalMps)
            UE_LOG(LogTemp,Display,TEXT("DRIFT split t=%.3f drift_mps=%.3f residual_mps=%.3f"),
                Now,LocalWater.SurfaceDriftEstimateMps->Size(),LocalWater.WaveOrbitalMps->Size());
        UE_LOG(LogTemp,Display,TEXT("DRIFT sample t=%.3f n=%d depth=%.3f surface=%.4f keel=%.4f m3=%.5f roll=%.4f trim=%.4f yaw=%.4f speed=%.3f range=%.3f force=%.2f air=%.2f hits=%d wind=%.2f flow=%.3f"),
            Now,Crew(),Points[0].surface-Points[0].bed,Points[0].surface,Sim.keel.z,Last.volume,
            Sim.heel,Sim.trim,Sim.yaw,Sim.velocity.length(),FVector::Dist2D(Origin,GetActorLocation())*.01,
            Last.bladeN,Last.airForce.length(),Hits,Points[0].wind.length(),Points[0].flow.length());
    }
    return true;
}

bool ADugout::Observe(FDriftwoodState& Out) const
{
    Out={};
    if (!HasAuthority() || !Waterway.IsValid() || !Waterway->Ready || !CraftId.IsValid() ||
        Reading.Craft!=CraftId || Reading.World!=Waterway->WorldId ||
        Reading.Digest!=Waterway->Digest || Reading.Revision!=Waterway->AuthoredRevision ||
        Reading.Seconds>Clock() || Clock()-Reading.Seconds>.25) return false;
    Out=Reading;
    return true;
}

void ADugout::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() && !Waterway.IsValid())
    {
        for (TActorIterator<AIsland> It(GetWorld());It;++It)
            if (It->WorldId==Identity && It->Ready) { Waterway=*It; break; }
    }
    if (HasAuthority())
    {
        if (!Waterway.IsValid() || Waterway->WorldId!=Identity || !Waterway->Ready)
        {
            Destroy();
            return;
        }
        for (int I=0;I<2;++I)
            if (Drivers[I].IsStale() || Attached[I].IsStale() ||
                (Seats[I].Rider && (!IsValid(Seats[I].Rider) || !Drivers[I].IsValid() ||
                 Drivers[I]->GetPawn()!=Seats[I].Rider)) || (!Seats[I].Rider && Drivers[I].IsValid()))
                Disembark(I,true);
        // Waymark Continue can teleport within the same WorldId. Never
        // overwrite the new destination by snapping that character back aboard.
        for (int I=0;I<2;++I)
        {
            auto* Walker=Attached[I].Get();
            if (!Walker || Walker!=Seats[I].Rider) continue;
            const FVector Offset=Walker->GetRootComponent()->GetRelativeLocation();
            const double X=Stroke(I,Clock()).seat*100.;
            if (Walker->GetAttachParentActor()!=this ||
                FVector::DistSquared(Offset,{X,0.,12.+Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()})>25.*25.)
            {
                Unseat(*Walker);
                Attached[I].Reset();
                Seats[I]={};
                Drivers[I].Reset();
                if (!Crew()) Raised=false;
                ForceNetUpdate();
                FitCrew();
            }
        }
        for (int I=0;I<2;++I)
            if (Seats[I].Rider && !Seats[I].ShiftTarget.IsNearlyZero() && Clock()-LastBalance[I]>.45)
                Balance(*Seats[I].Rider,0,0);
        const double Begin=bReport ? FPlatformTime::Seconds():0.;
        if (!Integrate(DeltaSeconds)) Recover();
        if (bReport)
        {
            const double Micros=(FPlatformTime::Seconds()-Begin)*1.e6;
            AccumulatedUs+=Micros;
            SlowestUs=FMath::Max(SlowestUs,Micros);
            ++TimedCalls;
        }
    }
    FitCrew();
    if (GetNetMode()!=NM_DedicatedServer) Animate();
}

bool ReadDriftwoodPose(const ACharacter& Walker,FDriftwoodPose& Out)
{
    const auto* Boat=Cast<ADugout>(Walker.GetAttachParentActor());
    return IsValid(Boat) && Boat->Pose(Walker,Out);
}

bool ADugout::Pose(const ACharacter& Walker,FDriftwoodPose& Out) const
{
    const int I=SeatOf(&Walker);
    if (I<0) return false;
    const auto S=Stroke(I,Clock());
    const auto& Frame=Timber->GetComponentTransform();
    Out.Seat=FTransform(Frame.GetRotation(),Frame.TransformPosition({S.seat*100.,0.,31.}));
    Out.StartSeconds=Seats[I].Start;
    Out.SeatOffsetCm=S.seat*100.;
    Out.Lean=S.lean;
    Out.Reach=S.reach;
    Out.Side=S.gripSide();
    Out.GripSide=S.handSide();
    const auto Body=S.body();
    Out.WindUp=Body.wind;
    Out.Press=Body.press;
    Out.FollowThrough=Body.follow;
    Out.FreeHand=Body.open;
    Out.Direction=S.direction;
    Out.Progress=S.active() ? FMath::Max(0.,S.time())/S.duration():0.;
    Out.Duration=S.active() ? S.duration():0.;
    const FVector Shaft=Driftwood::Point3(S.shaft());
    // Feather the actual blade and both grips together once the drive ends.
    const FQuat Orientation=Frame.GetRotation()*FRotationMatrix::MakeFromZX(Shaft,FVector::ForwardVector).ToQuat()*
        FQuat(FVector::UpVector,S.feather());
    Out.LeftGrip=FTransform(Orientation,Frame.TransformPosition(Driftwood::Point3(S.hand(false))*100.));
    Out.RightGrip=FTransform(Orientation,Frame.TransformPosition(Driftwood::Point3(S.hand(true))*100.));
    return true;
}

void ADugout::Animate()
{
    Timber->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Attitude.Y),0.,-FMath::RadiansToDegrees(Attitude.X)));
    RefreshCedar();
    RefreshWake();
    Sail->SetVisibility(Raised);
    Sail->SetRelativeRotation(FRotator(0.,FMath::RadiansToDegrees(Sheet),0.));
    for (int I=0;I<2;++I)
    {
        FDriftwoodPose Targets;
        const bool Held=IsValid(Seats[I].Rider) && Pose(*Seats[I].Rider,Targets);
        // Match the body actually shown to the rider. A first-person camera
        // can still show both hands through the near-view skeletal mesh.
        const ACharacter* Occupant=Held ? Seats[I].Rider.Get():nullptr;
        const auto* Eye=Occupant && Occupant->IsLocallyControlled() ?
            Cast<AHorizonController>(Occupant->GetController()):nullptr;
        bool Hide=false;
        if (Eye && Eye->FirstPersonWalk())
        {
            const auto* Display=Occupant->GetMesh();
            if (Display && Display->bOwnerNoSee)
            {
                const auto* Gear=Occupant->FindComponentByClass<UExplorerGear>();
                Display=Gear ? Gear->NearBody.Get() : nullptr;
            }
            Hide=!IsValid(Display) || !Display->IsRegistered() || !Display->IsVisible() || Display->bOwnerNoSee;
        }
        Oar[I]->SetCastHiddenShadow(Hide);
        Oar[I]->SetHiddenInGame(Hide);
        Oar[I]->SetVisibility(Held);
        if (!Held) continue;
        // Only the local occupied seat submits presentation. The upright
        // capsule feet are already at the bench. Gaze takes the maximum
        // of this drop and the fitted pose, never their sum.
        auto* Rider=Seats[I].Rider.Get();
        if (Rider->GetAttachParentActor()==this && Rider->IsLocallyControlled())
        {
            if (auto* Rig=UFreeGazeCamera::Find(Cast<APlayerController>(Rider->GetController())))
            {
                const auto Blade=Stroke(I,Clock());
                const double Effort=Blade.engaged() ? FMath::Min(1.,FMath::Abs(Blade.speed())/3.) : 0.;
                Rig->SubmitSeat(Rider->GetCapsuleComponent(),Targets.Seat.GetUnitAxis(EAxis::Z),
                    1.f,76.f,float(Blade.side*Effort));
            }
        }
        const auto& Top=Targets.Side>0 ? Targets.LeftGrip:Targets.RightGrip;
        const auto Tip=Timber->GetComponentTransform().TransformPosition(Driftwood::Point3(Stroke(I,Clock()).blade())*100.);
        Oar[I]->SetWorldTransform(FTransform(Top.GetRotation(),Tip));
    }
}
