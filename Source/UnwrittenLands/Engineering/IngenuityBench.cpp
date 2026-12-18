#include "IngenuityBench.h"
#include "Record.h"
#include "Millwright.h"
#include "MillSound.h"
#include "MillRigging.h"
#include "../Hydrology/WaterQuery.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
Ingenuity::Identity KeyOf(const FGuid& Id) { return {Id.A,Id.B,Id.C,Id.D}; }
}

AIngenuityBench::AIngenuityBench()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Bed")));
}

void AIngenuityBench::BeginPlay()
{
    Super::BeginPlay();
    // An isolated experiment, never simulate a second copy on a peer.
    if (!HasAuthority() || GetNetMode()!=NM_Standalone) return;
    Rig.Motion.Enabled=true;
    MakeParts();
    UpdateSchedule();
}

void AIngenuityBench::UpdateSchedule(double Seconds)
{
    if (!IsHidden()) Present(Seconds);
    SetActorTickEnabled(!Rig.Quiet() || (!IsHidden() && Rigging && Rigging->Awake()));
}

void AIngenuityBench::SetActorHiddenInGame(bool bNewHidden)
{
    Super::SetActorHiddenInGame(bNewHidden);
    if (!Wheel || !Rigging) return;
    if (bNewHidden) Sound->Stop();
    else Shown=-1;
    UpdateSchedule();
}

bool AIngenuityBench::AttachToSupport(APlayerController* Builder,AIsland* Island,FGuid Left,FGuid Right,
                                     TFunction<bool()> SupportsPresent)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel || !IsValid(Builder) ||
        !Builder->IsLocalController() || Builder->GetWorld()!=GetWorld() || !IsValid(Island) ||
        Island->GetWorld()!=GetWorld() || !Island->Ready || !Island->WorldId.IsValid() ||
        !Left.IsValid() || !Right.IsValid() || Left==Right ||
        !StructureId.IsValid() || Support.IsValid() || Rig.Parts) return false;
    if (!SupportsPresent || !SupportsPresent()) return false;
    ValidateMount=MoveTemp(SupportsPresent);
    SetOwner(Builder);
    Site=Island;
    SiteDigest=Island->Digest;
    SampleWorld=Island->WorldId;
    Support=Left;
    FarSupport=Right;
    Installation=FGuid::NewGuid();
    ++Revision;
    return true;
}

bool AIngenuityBench::MountedIn(FGuid World) const
{
    return (FieldStand || (Support.IsValid() && FarSupport.IsValid())) && IsValid(Site) && Site->Ready &&
           World==SampleWorld && Site->WorldId==World && Site->Digest==SiteDigest &&
           ValidateMount && ValidateMount();
}

bool AIngenuityBench::CanReach(APlayerController* PC) const
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !IsValid(PC) || PC!=GetOwner() ||
        !PC->IsLocalController() || !IsValid(PC->GetPawn()) || !MountedIn(SampleWorld))
        return false;
    const FVector Target=GateGrip().GetLocation();
    if (FVector::DistSquared(PC->GetPawn()->GetActorLocation(),Target)>FMath::Square(220.)) return false;
    FCollisionQueryParams Filter;
    Filter.AddIgnoredActor(PC->GetPawn());
    Filter.AddIgnoredActor(this);
    return !GetWorld()->LineTraceTestByChannel(PC->GetPawn()->GetPawnViewLocation(),Target,ECC_Visibility,Filter);
}

bool AIngenuityBench::InspectFor(APlayerController* PC,Ingenuity::FInspection& Out) const
{
    Out={};
    if (!CanReach(PC)) return false;
    Out.World=SampleWorld;
    Out.Structure=StructureId;
    Out.Support=Support;
    Out.FarSupport=FarSupport;
    Out.Installation=Installation;
    Out.Revision=Revision;
    Out.Describe(Rig,WindMps);
    return true;
}

bool AIngenuityBench::Available(APlayerController* PC,const Ingenuity::FInspection& Seen,Ingenuity::Action Op) const
{
    if (!CanReach(PC) || !Wheel || Revision==MAX_uint64 || !Installation.IsValid() ||
        Seen.Installation!=Installation || Seen.World!=SampleWorld || Seen.Structure!=StructureId ||
        Seen.Support!=Support || Seen.FarSupport!=FarSupport || Seen.Revision!=Revision) return false;
    auto Trial=Rig;
    return Trial.Command(Op);
}

bool AIngenuityBench::Request(APlayerController* PC,const Ingenuity::FInspection& Seen,Ingenuity::Action Op)
{
    return CanReach(PC) && Revision<MAX_uint64 && Installation.IsValid() &&
        Seen.Installation==Installation && Seen.World==SampleWorld && Seen.Structure==StructureId &&
        Seen.Support==Support && Seen.FarSupport==FarSupport && Seen.Revision==Revision && Operate(Op);
}

bool AIngenuityBench::Operate(Ingenuity::Action Action)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel) return false;
    if (Action==Ingenuity::Action::WindClutch && !Rig.Wind &&
        (!IsValid(Site) || !Site->Ready || !Site->WorldId.IsValid())) return false;
    if (!Rig.Command(Action)) return false;
    if (Preview) { Preview=false; Shown=-1; }
    ++Revision;
    if (!Rig.Wind) WindMps=-1.;
    UpdateSchedule();
    return true;
}

void AIngenuityBench::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if ((FieldStand || Support.IsValid()) && !MountedIn(SampleWorld))
    {
        // Invalidate old inspection tickets and close the drive once. Preserve
        // both reservoirs, battery and load for host reconciliation.
        Rig.Stop();
        Rig.Wind=false;
        Rig.Gate=0;
        Rig.Mode=Ingenuity::Lift;
        Rig.Circuit=Ingenuity::Wiring::Off;
        // The mount cannot vouch for any of the unprocessed interval.
        // Advance that interval at rest with the gate isolated. Keeping
        // whole steps in a non-ticking machine would lock all controls.
        Rig.Advance(0.);
        ++Revision;
        WindMps=-1.;
        UpdateSchedule();
        SetActorTickEnabled(false);
        return;
    }
    // Match the instrument and yaw to the most recent committed fixed
    // step, including when a render frame advances no simulation time.
    const double Pending=Rig.Debt+Seconds;
    const bool Stepping=Pending+1.e-12>=Rig.Step;
    if (Stepping || !Rig.Wind) WindMps=-1.;
    if (Stepping && Rig.Wind && IsValid(Site) && Site->Ready && Site->GetWorld()==GetWorld())
    {
        const auto Sample=Confluence::At(*Site,GetActorLocation());
        if (Sample.Body!=Confluence::EBody::Outside && (!SampleWorld.IsValid() || SampleWorld==Sample.World))
        {
            SampleWorld=Sample.World;
            // Estimated local exposure. Gust is normalized, never itself a speed.
            WindMps=Sample.WindMps.Size()*(.8+.2*FMath::Clamp(Sample.Gust,0.,1.));
            if (WindMps>0.)
                YawIntoWind=FMath::RadiansToDegrees(FMath::Atan2(Sample.WindMps.Y,Sample.WindMps.X))-GetActorRotation().Yaw;
        }
    }
    if (!Rig.Advance(Seconds,WindMps))
    {
        UE_LOG(LogTemp,Error,TEXT("INGENUITY clock out of range, fixture suspended"));
        if (Sound) Sound->Stop();
        SetActorTickEnabled(false);
        return;
    }
    if (!Stepping && !Rig.Quiet()) return;
    if (Rig.Quiet()) Rig.Meter={};
    UpdateSchedule(FMath::Min(.2,Pending-Rig.Debt));
}

bool AIngenuityBench::SavePayload(FGuid World, TArray<uint8>& Out) const
{
    Ingenuity::Payload Bytes;
    if (FieldStand || !HasAuthority() || GetNetMode()!=NM_Standalone ||
        (Support.IsValid() && !MountedIn(World)) ||
        !Ingenuity::Encode(Rig,KeyOf(World),KeyOf(StructureId),Bytes)) return false;
    Out.Reset();
    Out.Append(Bytes.data(),int32(Bytes.size()));
    return true;
}

bool AIngenuityBench::RestorePayload(FGuid World, const TArray<uint8>& In)
{
    if (FieldStand || !HasAuthority() || GetNetMode()!=NM_Standalone || !Wheel ||
        (Support.IsValid() && !MountedIn(World)) ||
        !Ingenuity::DecodeBytes({In.GetData(),size_t(In.Num())},KeyOf(World),KeyOf(StructureId),Rig))
        return false;
    SampleWorld=World;
    Preview=false;
    Shown=-1;
    if (Support.IsValid()) Installation=FGuid::NewGuid();
    ++Revision;
    WindMps=-1.;
    UpdateSchedule();
    return true;
}

FTransform AIngenuityBench::GateGrip() const
{
    return GateHandle ? GateHandle->GetComponentTransform() : GetActorTransform();
}

void AIngenuityBench::MakeParts()
{
    UStaticMesh* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Round=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    UMaterialInterface* Paint=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Finish=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
    if (!Cube || !Round || !Paint || !Finish) return;
    namespace Shop=Ingenuity::Millwright;

    Groups.SetNum(6);
    Sound=MakeShared<Ingenuity::FMillSound>();
    TArray<UMaterialInstanceDynamic*> Finishes;
    for (FLinearColor C : {Timber,FLinearColor(.055f,.09f,.12f),FLinearColor(.84f,.46f,.12f),
            FLinearColor(.03f,.46f,.63f),FLinearColor(.84f,.73f,.48f),FLinearColor(.8f,.16f,.04f)})
    {
        auto* M=UMaterialInstanceDynamic::Create(Paint,this);
        M->SetVectorParameterValue(TEXT("Color"),C);
        Finishes.Add(M);
    }
    enum { Wood, Iron, Brass, Water, Linen, Red };
    int Stage=0;
    auto Pivot=[&](FVector P)
    {
        auto* C=NewObject<USceneComponent>(this);
        C->SetupAttachment(GetRootComponent());
        C->SetRelativeLocation(P);
        C->RegisterComponent();
        return C;
    };
    auto Piece=[&](FVector P,FVector Size,int FinishIndex,bool Circular=false,
                   FRotator Rot=FRotator::ZeroRotator,USceneComponent* Parent=nullptr)
    {
        auto* C=NewObject<UStaticMeshComponent>(this);
        C->SetupAttachment(Parent ? Parent : GetRootComponent());
        C->SetStaticMesh(Circular ? Round : Cube);
        C->SetMaterial(0,Finishes[FinishIndex]);
        C->SetRelativeTransform(FTransform(Rot,P,Size*.01));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCanEverAffectNavigation(false);
        C->RegisterComponent();
        Groups[Stage].Add(C);
        return C;
    };
    const FRotator AlongX(90,0,0), AlongY(0,0,90);
    Marker=Piece({0,0,0},{18,18,18},Brass,true,AlongX);
    Stage=1;
    Shop::FJoinery Frame;
    for (int I=0;I<11;++I)
    {
        const double X=-87.+I*20.;
        Frame.Rail({X,-250.,1.},{X,190.,1.},19.65,10.,Shop::Grain(Timber,I));
    }
    for (double X : {-94.,120.})
        Frame.Rail({X,-250.,-1.},{X,190.,-1.},6.,10.,Shop::Gunmetal);
    for (double Y : {-245.,-153.,-58.,34.,135.,185.})
        Frame.Rail({-96.,Y,-3.},{122.,Y,-3.},6.,6.,Shop::Heart);
    for (double Y : {-227.,-142.})
    {
        for (double X : {-40.,40.})
        {
            Frame.Rail({X,Y,4.},{X,Y,151.},12.,12.,Shop::Heart);
            for (double Z : {15.,115.,140.})
                Frame.Rail({X,Y,Z},{X,Y,Z+4.},14.,14.,Shop::Bronze);
        }
        Frame.Rail({-54.,Y,145.},{54.,Y,145.},12.,12.,Shop::Oak);
    }
    Frame.Rail({-43.,-224.,45.},{-43.,-148.,141.},7.,7.,Shop::Oak);
    Frame.Rail({-36.,-144.,45.},{-36.,-222.,141.},7.,7.,Shop::Oak);
    auto Tank=[&](double X,double Y,double Base)
    {
        for (double Side : {-1.,1.})
        {
            for (int K=0; K<8; ++K)
            {
                const double At=X-45.5+K*13.;
                Frame.Rail({At,Y+Side*51.,Base},{At,Y+Side*51.,Base+100},12.9,4.,
                    Shop::Grain(Shop::Oak,K+Side));
            }
            const double Edge=Y+Side*47.;
            Frame.Rail({X-51.,Edge,Base},{X-51.,Edge,Base+102},8.,9.,Shop::Heart);
            for (double Z : {4.,50.,96.})
                Frame.Rim({X-56.,Edge,Base+Z},.25,2.,2.,Shop::Bronze,8);
        }
        for (int K=0;K<9;++K)
        {
            const double D=Y-44.+K*11.;
            Frame.Rail({X+49.,D,Base},{X+49.,D,Base+100.},4.,10.9,Shop::Grain(Shop::Heart,K));
        }
        for (double Z : {0.,100.})
        {
            Frame.Rail({X-51.,Y-54.,Base+Z},{X-51.,Y+54.,Base+Z},8.,6.,Shop::Gunmetal);
            Frame.Rail({X+50.,Y-54.,Base+Z},{X+50.,Y+54.,Base+Z},8.,6.,Shop::Gunmetal);
        }
        for (int K=1;K<10;++K)
            Frame.Rail({X-55.,Y-43.,Base+10*K},{X-55.,Y-43.+(K==5 ? 15. : 8.),Base+10*K},1.,1.,Shop::Cream);
        Piece({X,Y,Base+1.},{100,100,2},Iron);
        return Piece({X,Y,Base+50},{100,98,100},Water);
    };
    Upper=Tank(0,-185,150);
    Lower=Tank(70,-110,0);
    Groups[Stage].Add(Frame.FinishOn(GetRootComponent(),Finish));
    FloatArm=Piece({-56.,-146.,240.},{6.,18.,5.},Red);
    Piece({0,-126,150},{12,12,22},Brass,true,AlongY);
    // Lever slides in the iron guide. The fork and gate stem are fixed
    // to the guide below the inlet, outside the swept paddle radius.
    Piece({-18,-128,150},{8,8,39},Brass,true,AlongX);
    Piece({-36,-128,141},{8,8,49},Iron,true);
    for (double Z : {118.,163.}) Piece({-36.,-128.,Z},{12.,12.,4.},Brass,true);
    GateHandle=Pivot({-60,-128,124});
    // Cylinder length is local Z before the roll onto the Y axis.
    Piece({0,0,0},{5,5,30},Red,true,AlongY,GateHandle);
    Piece({12,0,0},{4,4,25},Brass,true,AlongX,GateHandle);
    Piece({24.,0.,0.},{11.,11.,6.},Brass,true,FRotator::ZeroRotator,GateHandle);

    Stage=2;
    Piece({30,-65,55},{20,22,106},Wood);
    Piece({0,-65,105},{15,15,94},Iron,true,AlongX);
    Piece({0,-120,109},{12,12,82},Brass,true);
    Piece({-6,-116,146},{16,15,4},Brass);
    constexpr double Height=78./Ingenuity::FlowTrace::Slices;
    for (int I=0;I<Ingenuity::FlowTrace::Slices;++I)
        Jet.Add(Piece({-9,-111,146.-(I+.5)*Height},{3,11,Height},Water));
    for (int I=0;I<10;++I)
        Spray.Add(Piece({-13.,-120.,74.},{1.5,1.5,4.},I%4 ? Water : Linen,true));
    Piece({16,-114,65},{48,15,6},Brass);
    for (int Side : {-1,1}) Piece({16,-114.+Side*8,69},{48,3,10},Iron);
    Wheel=Pivot({0,-65,105});
    Shop::FJoinery Wheelwork;
    Wheelwork.Runner();
    Groups[Stage].Add(Wheelwork.FinishOn(Wheel,Finish));

    Stage=3;
    auto Cog=[&](double Y,int Teeth,double Radius,FLinearColor Metal)
    {
        auto* Hub=Pivot({-45,Y,105});
        Shop::FJoinery Body;
        Body.Cog(Teeth,Radius,Metal);
        Groups[Stage].Add(Body.FinishOn(Hub,Finish));
        return Hub;
    };
    Pinion=Cog(-65,8,20,Shop::Gunmetal);
    Gear=Cog(15,24,60,Shop::Enamel);
    Coupler=Piece({-29,15,105},{25,25,9},Brass,true,AlongX);
    Piece({-10,15,105},{20,20,60},Iron,true,AlongX);
    Piece({13,15,109},{16,15,218},Wood);
    Piece({13,74,215},{16,148,15},Wood);
    for (int Y : {35,115})
        Piece({-9,double(Y),215},{20,20,34},Brass,true,AlongX);
    // The moving falls are tangent to the brass cheeks. Fit the quarter
    // turns on the crowns, leaving only the free runs to the strand solver.
    Shop::FJoinery Crowns;
    for (double Side : {-1.,1.})
    {
        auto Point=[Side](double T)
        {return FVector(-10.,75.+Side*(40.+10.*FMath::Sin(T)),215.+10.*FMath::Cos(T));};
        for (int N=0;N<8;++N)
            Crowns.Rail(Point(N*UE_DOUBLE_PI/16.),Point((N+1)*UE_DOUBLE_PI/16.),2.1,2.1,Shop::Cream);
    }
    Groups[Stage].Add(Crowns.FinishOn(GetRootComponent(),Finish));
    Crate=Pivot({-10,115,32});
    Piece({0,0,0},{42,54,44},Wood,false,FRotator::ZeroRotator,Crate);
    for (int Y : {-19,19})
        Piece({0,double(Y),0},{44,5,46},Brass,false,FRotator::ZeroRotator,Crate);
    Piece({-22,0,0},{4,52,5},Iron,false,FRotator(0,0,34),Crate);

    Stage=4;
    // A small chain drives the generator input at rotor speed. Its
    // electrical clutch is downstream from the visible input sprocket.
    Shop::FJoinery Works;
    Works.Rim({-32.,-65.,105.},6.,10.,5.,Shop::Gunmetal,24);
    Dynamo=Pivot({-32.,-65.,37.});
    Shop::FJoinery Sprocket;
    Sprocket.Rim({},1.,9.,6.,Shop::Bronze,24);
    Sprocket.Rail({-3.5,0.,-8.},{-3.5,0.,8.},1.,3.,Shop::Vermilion);
    Groups[Stage].Add(Sprocket.FinishOn(Dynamo,Finish));
    Piece({-10,-65,37},{28,28,34},Iron,true,AlongX);
    Works.Rail({-12.,-65.,6.},{-12.,-65.,34.},28.,23.,Shop::Gunmetal);
    for (int K=0; K<10; ++K) Works.Rim({-21.+2.4*K,-65.,37.},13.,15.,1.4,Shop::Copper,24);
    // Lead rails and a battery with a mechanical charge indicator.
    for (double X : {-30.,-34.})
    {
        Works.Rail({X,-65.,10.},{X,135.,10.},1.6,1.6,Shop::Copper);
        Works.Rail({X,135.,10.},{-77.,135.,10.},1.6,1.6,Shop::Copper);
    }
    Works.Rail({-71.,88.,23.},{-71.,171.,23.},34.,34.,Shop::Enamel);
    for (double Y : {90.,112.,168.})
        Works.Rail({-71.,Y,6.},{-71.,Y,41.},36.,3.,Shop::Bronze);
    Works.Rail({-88.,117.,23.},{-88.,163.,23.},2.,16.,Shop::Gunmetal);
    CellGauge=Piece({-90,118,23},{2,1,12},Water);
    Selector=Pivot({-92.,101.,23.});
    Piece({0.,0.,4.},{4.,5.,15.},Red,false,FRotator::ZeroRotator,Selector);
    Piece({-1.,0.,11.},{6.,6.,6.},Brass,true,AlongX,Selector);
    for (int K=0;K<5;++K)
        Works.Rim({-89.,119.+K*10.,34.},.2,1.,1.,Shop::Cream,8);
    Works.Rail({14.,19.,168.},{14.,64.,210.},9.,10.,Shop::Heart);
    Works.Rail({14.,15.,209.},{14.,15.,258.},12.,12.,Shop::Heart);
    Works.Rail({14.,13.,252.},{14.,187.,252.},12.,12.,Shop::Oak);
    Works.Rail({14.,15.,213.},{14.,60.,252.},7.,8.,Shop::Bronze);
    Piece({56,-148,100},{8,8,171},Brass,true);
    Piece({56,-148,38},{25,25,22},Iron,true,AlongX);
    Piece({56,-178,55},{9,9,60},Brass,true,AlongY);
    Piece({-55,-208,104},{10,10,98},Iron,true);
    Piece({0,-208,55},{9,9,116},Brass,true,AlongX);
    Piece({-55,-208,154},{9,9,20},Brass,true,AlongX);
    PumpIndicator=Piece({-61,-208,103},{4,6,92},Water);
    // The Bourdon-style gauge covers the 0..60 kPa casing rating.
    Piece({-56,-208,44},{25,25,5},Brass,true,AlongX);
    Piece({-59,-208,44},{22,22,2},Linen,true,AlongX);
    const FVector Dial(-60.15,-208.,44.);
    for (int I=0;I<=12;++I)
    {
        const double A=FMath::DegreesToRadians(130.-I*(260./12.));
        const FVector D(0.,FMath::Sin(A),FMath::Cos(A));
        Works.Rail(Dial+D*(I%2 ? 8.8 : 7.6),Dial+D*10.3,.55,.55,
            I>=11 ? Shop::Vermilion : Shop::Gunmetal);
    }
    Needle=Pivot({-61.,-208.,44.});
    Piece({0,0,3.3},{.8,1.,11.},Red,false,FRotator::ZeroRotator,Needle);
    Piece({-.55,0,0},{3.,3.,1.5},Iron,true,AlongX,Needle);
    for (double Z : {56.,150.})
        Works.Rim({-55.,-208.,Z},4.6,8.,4.,Shop::Bronze,16,FVector::UpVector);
    RiserA=Piece({-63.,-208.,59.},{2.,5.,4.},Linen);
    RiserB=Piece({-63.,-208.,103.},{2.,5.,4.},Linen);
    auto Lantern=[&](double Y,UPointLightComponent*& Light,UMaterialInstanceDynamic*& Glass)
    {
        Works.Rail({-49.,Y,252.},{17.,Y,252.},6.,6.,Shop::Gunmetal);
        Works.Rim({-51.,Y,252.},.4,2.5,5.,Shop::Bronze,12);
        Works.Rail({-42.,Y,242.},{-42.,Y,252.},3.,3.,Shop::Bronze);
        for (double Z : {217.,240.})
            Works.Rim({-42.,Y,Z},1.,12.,3.,Shop::Bronze,16,FVector::UpVector);
        Works.Rim({-42.,Y,243.},1.,8.,4.,Shop::Gunmetal,16,FVector::UpVector);
        for (int K=0;K<6;++K)
        {
            const double Angle=K*UE_DOUBLE_PI/3.;
            const FVector Foot(-42.+10.*FMath::Cos(Angle),Y+10.*FMath::Sin(Angle),216.);
            Works.Rail(Foot,Foot+FVector(0,0,25),1.3,1.3,Shop::Gunmetal);
        }
        auto* Globe=Piece({-42.,Y,228.},{18.,18.,22.},Linen,true);
        auto* Glow=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));
        Glass=Globe->CreateDynamicMaterialInstance(0,Glow ? Glow : Paint);
        Light=NewObject<UPointLightComponent>(this);
        Light->SetupAttachment(GetRootComponent());
        Light->SetRelativeLocation({-60.,Y,219.});
        Light->SetLightColor(FLinearColor(1.f,.48f,.12f));
        Light->SetAttenuationRadius(225.f);
        Light->SetCastShadows(false);
        Light->SetIntensity(0.f);
        Light->RegisterComponent();
    };
    Lantern(91.,Lamp,GlassA);
    Lantern(164.,LampB,GlassB);
    Lantern(127.5,LampC,GlassC);
    Groups[Stage].Add(Works.FinishOn(GetRootComponent(),Finish));

    // The optional weather attachment uses the shared yaw estimate. Keep
    // the swept disc inside the same reserved footprint at every bearing.
    WindHead=Pivot({55.,-52.,231.});
    Vanes=NewObject<USceneComponent>(this);
    Vanes->SetupAttachment(WindHead);
    Vanes->SetRelativeLocation({-11.,0.,0.});
    Vanes->RegisterComponent();
    Shop::FJoinery Rotor,Stand;
    Stand.Rail({0.,0.,-225.},{0.,0.,0.},10.,10.,Shop::Heart);
    Stand.FinishOn(WindHead,Finish);
    Rotor.Rim({},1.,8.,9.,Shop::Bronze,24);
    for (int I=0;I<6;++I)
    {
        const auto Q=FRotator(0,0,I*60.);
        const auto D=Q.RotateVector(FVector::UpVector);
        Rotor.Rail(6.*D,56.*D,4.,3.,Shop::Oak);
        Rotor.Rail(19.*D,53.*D,2.,14.,I==0 ? Shop::Vermilion : Shop::Cream);
    }
    Rotor.FinishOn(Vanes,Finish);

    // Optional bench attachment. Open belt, radii 5 and 10 cm, centres 60 cm.
    Stage=5;
    MotorPulley=Pivot({-80,-60,29});
    Crank=Pivot({-80,0,29});
    Piece({0,0,0},{10,10,6},Brass,true,AlongX,MotorPulley);
    Piece({-4,2,0},{3,3,3},Red,false,FRotator::ZeroRotator,MotorPulley);
    Piece({0,0,0},{20,20,6},Brass,true,AlongX,Crank);
    Piece({-4,8,0},{4,4,8},Red,true,AlongX,Crank);
    Rigging=MakeShared<Ingenuity::FMillRigging>();
    Rigging->Build(GetRootComponent(),Finish,Groups);
    Piece({-70,-28,14},{12,96,16},Wood);
    for (int Y : {-60,0})
    {
        Piece({-70,double(Y),25},{10,9,15},Iron);
        Piece({-75,double(Y),29},{5,5,12},Iron,true,AlongX);
    }
    Piece({-77,55,20},{20,74,6},Iron);
    Linkage=Piece({-87,0,0},{4,30,4},Iron);
    Slider=Pivot({-87,0,29});
    Piece({0,0,0},{9,12,12},Red,false,FRotator::ZeroRotator,Slider);
    Piece({0,31,0},{3,52,5},Linen,false,FRotator::ZeroRotator,Slider);
    for (int K=0;K<12;++K)
        Piece({0,10.+4*K,-2.4},{3,2.8,2.8},Linen,false,FRotator(0,0,45),Slider);
}

void AIngenuityBench::Present(double Seconds)
{
    if (!Wheel) return;
    const bool Saw=Rig.Parts==4 && (Rig.Mode==Ingenuity::Saw || Rig.Motion.Saw.Speed>0.);
    Rigging->Update(Rig,Rig.Parts+int(Preview && Rig.Parts<4),Saw,Seconds,YawIntoWind);
    if (Rig.Parts!=Shown)
    {
        Shown=Rig.Parts;
        const int Visible=Shown+int(Preview && Shown<4);
        GateHandle->SetVisibility(Visible>=1);
        for (int I=1; I<=4; ++I)
            for (auto* C : Groups[I]) C->SetVisibility(I<=Visible);
        Marker->SetVisibility(Shown<4);
        if (Shown<4)
        {
            const int Indices[]={0,2,6,8};
            const auto& Port=Ingenuity::Ports[Indices[Shown]];
            Marker->SetRelativeLocation(FVector(Shown==3 ? -77 : Port.Xcm-24,Port.Ycm,Port.Zcm));
        }
    }
    const auto& Train=Ingenuity::WinchTrain(Rig.Ratio==6);
    const double Degrees=FMath::RadiansToDegrees(FMath::Fmod(Rig.Angle,6.*UE_DOUBLE_PI));
    Wheel->SetRelativeRotation(FRotator(0,0,-Degrees));
    Pinion->SetRelativeRotation(FRotator(0,0,-Degrees));
    // Visible mesh is always 8:24. The optional low range is inside the winch.
    Gear->SetRelativeRotation(FRotator(0,0,7.5-Train.Rotation(Ingenuity::GearShaft,Degrees)));
    Dynamo->SetRelativeRotation(FRotator(0,0,-Train.Rotation(Ingenuity::GeneratorShaft,Degrees)));
    Coupler->SetRelativeLocation({-29.+16.*(Rig.Motion.Enabled ? Rig.Motion.Coupler.At : double(Rig.Unloaded)),15.,105.});
    Selector->SetRelativeRotation(FRotator(0.,0.,-54.+27.*(Rig.Motion.Enabled ? Rig.Motion.Selector.At : int(Rig.Circuit))));
    FloatArm->SetRelativeLocation({-56.,-146.,150.+100.*Rig.Tanks.UpperM3});
    FloatArm->SetVisibility(Rig.Parts>=3 && Rig.FloatStop);
    const double Charge=Rig.Cell.StoredJ/Ingenuity::BatteryCapacityJ;
    CellGauge->SetRelativeScale3D({.02,.44*FMath::Max(.0001,Charge),.12});
    CellGauge->SetRelativeLocation({-90.,118.+22.*Charge,23.});
    if (WindHead->IsVisible()!=(Rig.Parts>=3))
        WindHead->SetVisibility(Rig.Parts>=3,true);
    if (Rig.Parts>=3)
    {
        WindHead->SetRelativeRotation(FRotator(0.,Rigging->Bearing.At,0.));
        Vanes->SetRelativeRotation(FRotator(0.,0.,-FMath::RadiansToDegrees(Rigging->VaneAngle)));
    }
    GateHandle->SetRelativeLocation({-60,-128,124.+32.*Rig.Aperture()});
    Crate->SetRelativeLocation({-10,115,32.+100.*Rig.Height});
    auto Column=[](USceneComponent* C,double Bottom,double Length)
    {
        FVector P=C->GetRelativeLocation(), Size=C->GetRelativeScale3D();
        P.Z=Bottom+Length*.5;
        Size.Z=FMath::Max(.0001,Length*.01);
        C->SetRelativeLocation(P);
        C->SetRelativeScale3D(Size);
    };
    Column(Upper,150,100.*Rig.Tanks.UpperM3);
    Column(Lower,0,100.*Rig.Tanks.LowerM3);
    const auto& Trace=Rig.Motion.Flow;
    auto Falling=[&](double DropM){return Rig.Motion.Enabled ? Trace.At(DropM) : Rig.Meter.Water.FlowM3s;};
    for (int I=0;I<Jet.Num();++I)
    {
        const double Drop=.78*(I+.5)/Jet.Num();
        const double Q=Falling(Drop);
        Jet[I]->SetVisibility(Rig.Parts>=2 && Q>0.);
        if (Q<=0.) continue;
        const double Scale=FMath::Sqrt(Q/.025)/FMath::Pow(1.+2.2*Drop,.25);
        Jet[I]->SetRelativeScale3D({.03*Scale,.11*Scale,.78/Jet.Num()});
    }
    const double Flow=FMath::Clamp(Falling(.78)/.025,0.,1.);
    for (int32 I=0;I<Spray.Num();++I)
    {
        const bool Splash=Rig.Parts>=2 && I<Flow*Spray.Num();
        Spray[I]->SetVisibility(Splash);
        if (!Splash) continue;
        const double T=FMath::Frac((Rig.Motion.Enabled ? Trace.SprayM : Rig.Meter.DownM)*2.1+.371*I);
        Spray[I]->SetRelativeLocation({-10.-T*(8.+I),-112.+(I%3-1)*11.*T,
            71.+(62.+3.*I)*Flow*T*(1.-T)});
    }
    // Integrate the two flows separately. A simultaneous draw and return
    // may leave a nearly level tank even though both lines are moving.
    const double Level=Rig.Motion.Enabled ? Trace.RiserCm : (Rig.Meter.Return.FlowM3s<0. ? 92. : 0.);
    const bool Pumping=Rig.Parts==4 && Level>0.;
    PumpIndicator->SetVisibility(Pumping);
    Needle->SetRelativeRotation(FRotator(0.,0.,130.-260.*FMath::Clamp(Rigging->Pressure.At/60000.,0.,1.)));
    if (Pumping) Column(PumpIndicator,57.,Level);
    auto Tracer=[&](USceneComponent* MarkerMesh,double Offset)
    {
        const double Cm=FMath::Fmod(100.*(Rig.Motion.Enabled ? Trace.RiseM : Rig.Meter.UpM)+Offset,88.);
        const bool Inside=Pumping && Cm+4.<=Level && Rig.Meter.Return.FlowM3s<0.;
        MarkerMesh->SetVisibility(Inside);
        if (Inside) MarkerMesh->SetRelativeLocation({-63.,-208.,59.+Cm});
    };
    Tracer(RiserA,0.);
    Tracer(RiserB,44.);
    if (Saw!=ShowingSaw)
    {
        ShowingSaw=Saw;
        for (auto* C : Groups[5]) C->SetVisibility(Saw);
    }
    if (Saw)
    {
        const double Theta=Rig.Tool.Angle;
        const double Y=100.*Rig.Tool.Radius*FMath::Cos(Theta);
        const double Z=100.*Rig.Tool.Radius*FMath::Sin(Theta);
        const double Guide=100.*Rig.Tool.Position(Theta);
        MotorPulley->SetRelativeRotation(FRotator(0,0,-FMath::RadiansToDegrees(Theta*Rig.Tool.Ratio)));
        Crank->SetRelativeRotation(FRotator(0,0,-FMath::RadiansToDegrees(Theta)));
        Linkage->SetRelativeLocationAndRotation({-87,.5*(Guide+Y),29.+.5*Z},
            FRotator(0,0,FMath::RadiansToDegrees(FMath::Atan2(Z,Guide-Y))));
        Slider->SetRelativeLocation({-87,Guide,29});
    }
    auto Illuminate=[this](UPointLightComponent* Light,UMaterialInstanceDynamic* Glass,int Index)
    {
        const double Watts=Rig.Motion.Enabled ? Rig.Motion.Filament[Index].At : Rig.LampW(Index);
        if (LastWatts[Index]==Watts) return;
        LastWatts[Index]=Watts;
        Light->SetIntensity(float(165.*Watts));
        if (Glass)
        {
            const float Glow=float(8.*Watts);
            Glass->SetVectorParameterValue(TEXT("Color"),FLinearColor(Glow,Glow*.54f,Glow*.12f,1.f));
        }
    };
    Illuminate(Lamp,GlassA,0);
    Illuminate(LampB,GlassB,1);
    Illuminate(LampC,GlassC,2);
    Sound->Present(*this,Rig);
}
