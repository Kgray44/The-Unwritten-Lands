#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../../Horizon.h"
#include "../../Hydrology/WaterQuery.h"
#include "UnrealClient.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "../WoodlandDisplay.h"
#include "Walk.h"
#include "../../../../Tests/Landscape/CanopyWalk.h"
#include "../../../../Tests/Landscape/CanopyLight.h"
#include "Pinch.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Presentation.h"
#include "LivingCanopyResponse.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#if __has_include("../../Landscape/FloorStation.h")
#include "../../Landscape/FloorStation.h"
#endif

namespace Verdant::Ecoregions::FieldWalk
{
// Private BookRoute only. No delegate or steering is installed at startup.
// Keep no borrowed terrain, collision, canopy or component references.
struct Trial
{
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<APlayerController> Controller;
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<ACharacter> Pawn;
    FGuid Identity;
    FTransform Origin;
    FDelegateHandle TickHandle,CleanupHandle;
    Traverse::Route Path;
    Traverse::Walk Guide;
    Traverse::Bypass Side=Traverse::Bypass::None;
    bool Reverse=false,Placed=false,Started=false,Done=false;
    unsigned SampleIndex=0,Target=0,Visits=0;
    float Radius=0,Half=0;
    FVector LastCenter=FVector::ZeroVector,Start=FVector::ZeroVector;
    double Time=0.,ProgressTime=0.,Best=1.e9,Settled=0.;
    std::optional<Traverse::Stop> Pending;
    bool Listen=false,Recording=false;
    double RecordStart=0.;
    // Paired visual survey only. The pawn, route and physical tests stay live.
    bool Panorama=false;
    TWeakObjectPtr<UDirectionalLightComponent> DayKey;
    bool LightPair=false;
    unsigned Bearing=0;
    double TurnStart=0.;
    FVector ReferenceEye=FVector::ZeroVector,ReferenceCenter=FVector::ZeroVector;
    // ExplorerFraming keeps up to 32 cm of eye lead along the facing.
    // Compare offsets in yaw-local space while preserving the real camera.
    static FVector FacingOffset(const FVector& Eye,const FVector& Center,double Yaw)
    {
        return FRotator(0.,Yaw,0.).UnrotateVector(Eye-Center);
    }

    // Only the isolated game's deterministic output mix. No microphone,
    // global desktop device, gain changes or environmental overrides.
    void FinishAudio(bool Keep)
    {
        if (!Recording) return;
        Recording=false;
        if (!Controller.IsValid() || !World.IsValid() || World->bIsTearingDown) return;
        const unsigned Vertex=Path.Stations[unsigned(*Pending)];
        FString Name=Keep ? FString::Printf(TEXT("%08x-%u-%d-%u"),
            Path.Digest,unsigned(Path.Area),int(Reverse),Vertex) : FString(TEXT("V15_Incomplete"));
        if (Side!=Traverse::Bypass::None) Name+=FString::Printf(TEXT("-side%u"),unsigned(Side));
        UAudioMixerBlueprintLibrary::StopRecordingOutput(Controller.Get(),
            EAudioRecordingExportType::WavFile,Name,TEXT(""));
        UE_LOG(LogTemp,Display,TEXT("V15_EXPORT name=%s requested=1 seconds=%.3f keep=%d"),
            *Name,Time-RecordStart,int(Keep));
    }

    FRotator BearingToTarget() const
    {
        const auto& To=Path.Path[Target];
        const auto& From=Path.Path[Reverse ? Target+1 : Target-1];
        return Origin.TransformVectorNoScale(FVector(To.X-From.X,To.Y-From.Y,0.)).Rotation();
    }
    explicit Trial(bool Back):Guide(Back),Reverse(Back) {}

    unsigned Count() const { return unsigned(Path.Path.size()-1); }
    unsigned At(unsigned I) const { return Reverse ? Count()-I : I; }

    void Describe(const FHitResult& Hit) const
    {
        const auto* Batch=Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
        if (!Batch) return;
        FTransform Pose;
        if (Hit.Item<0 || !Batch->GetInstanceTransform(Hit.Item,Pose,true)) return;
        const auto P=Origin.InverseTransformPosition(Pose.GetLocation())*.01;
        const auto S=Pose.GetScale3D();
        UE_LOG(LogTemp,Display,TEXT("V15_OBSTACLE side=%u probe=%u mesh=%s item=%d count=%d xyz_m=%.5f,%.5f,%.5f yaw=%.3f scale=%.4f,%.4f,%.4f penetration=%d"),
            unsigned(Side),SampleIndex,*GetNameSafe(Batch->GetStaticMesh().Get()),Hit.Item,Batch->GetInstanceCount(),
            P.X,P.Y,P.Z,Pose.Rotator().Yaw,S.X,S.Y,S.Z,int(Hit.bStartPenetrating));
    }

    bool Ground(const FHitResult& Hit) const
    {
        return Hit.IsValidBlockingHit() && Hit.GetActor()==Island.Get() &&
            Hit.GetComponent() && Hit.GetComponent()->IsA<UGenesisTerrain>() &&
            Pawn->GetCharacterMovement()->IsWalkable(Hit);
    }

    // Quarter-metre support probes. Sweep the actual capsule down to
    // collision, then across to the next support in BOTH directions. No
    // actor-level terrain ignore (the same actor owns boulders and trunks).
    bool Probe(double Clock)
    {
        const unsigned A=std::min(Count()-1,SampleIndex/16);
        const auto& P=Path.Path[At(A)];
        const auto& Q=Path.Path[At(A+1)];
        const double T=(SampleIndex-16*A)/16.;
        const FVector Base=Origin.TransformPosition(FVector(P.X+(Q.X-P.X)*T,
            P.Y+(Q.Y-P.Y)*T,std::lerp(P.GroundM,Q.GroundM,T))*100.);
        double Z=0.;
        if (!Island->FloorAt(Base,Z) || FMath::Abs(Base.Z-Origin.GetLocation().Z-Z)>3. ||
            Island->WaterAt(Base,Clock).Valid) return false;
        const auto* Cap=Pawn->GetCapsuleComponent();
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(VerdantWalk),false,Pawn.Get());
        const FCollisionResponseParams Response(Cap->GetCollisionResponseToChannels());
        const auto Shape=Cap->GetCollisionShape();
        FHitResult Hit;
        auto Sweep=[&](const FVector& From,const FVector& To)
        {
            return World->SweepSingleByChannel(Hit,From,To,FQuat::Identity,
                Cap->GetCollisionObjectType(),Shape,Params,Response);
        };
        if (!Sweep(Base+FVector(0,0,Half+44.),Base+FVector(0,0,Half-10.)) || !Ground(Hit))
        {
            Describe(Hit);
            UE_LOG(LogTemp,Warning,TEXT("V15_SUPPORT x=%.2f y=%.2f hit=%s item=%d"),
                P.X+(Q.X-P.X)*T,P.Y+(Q.Y-P.Y)*T,*GetNameSafe(Hit.GetComponent()),Hit.Item);
            return false;
        }
        const FVector Center=Hit.Location+FVector(0,0,2.15);
        if (!SampleIndex) Start=Center;
        else if (Sweep(LastCenter,Center) || Sweep(Center,LastCenter))
        {
            Describe(Hit);
            UE_LOG(LogTemp,Warning,TEXT("V15_BLOCK from=%u to=%u sub=%u hit=%s item=%d"),
                At(A),At(A+1),SampleIndex-16*A,*GetNameSafe(Hit.GetComponent()),Hit.Item);
            return false;
        }
        LastCenter=Center;
        return true;
    }

    bool Observe(const FVector& Feet,double Clock)
    {
        const unsigned Stop=unsigned(*Pending);
        const unsigned Vertex=Path.Stations[Stop];
        const auto& Q=Path.Path[Vertex];
        if (std::hypot(Feet.X-Q.X,Feet.Y-Q.Y)>.30 || std::abs(Feet.Z-Q.GroundM)>.35 ||
            Stop!=(Reverse ? Traverse::Stops-1-Visits : Visits)) return false;
        const auto& W=*Island->ReadyValley();
        const auto& T=*Island->ReadyCanopy();
        const auto G=T.At(W,Feet.X,Feet.Y);
        const auto Site=W.At(Feet.X,Feet.Y);
        if (!Site) return false;
        const bool Grouped=Wildwood::ReviewLayer(TEXT("V15Stand"));
        const auto C=Grouped ? Neighbourhood(W,Feet.X,Feet.Y,*Site,std::nullopt,Island->RegionalProfiles()) :
            Sample(W,Feet.X,Feet.Y,*Site,std::nullopt,Island->RegionalProfiles());
        const FVector2D Airflow=Island->WindAt(Clock);
        const auto L=Present(W,T,Feet.X,Feet.Y,
            {Airflow.X,Airflow.Y,Island->RainAt(Pawn->GetActorLocation(),Clock)},Island->RegionalProfiles(),{},Grouped);
        if (!G || !C || !L) return false;
        if (Wildwood::ReviewLayer(TEXT("LivingCanopyRegions")))
        {
            const auto Regions=Island->CanopyRegions;
            if (!Regions) return false;
            const auto Plot=Regions->At(W,T,Q.X,Q.Y,Island->RegionalProfiles());
            const auto Sole=Regions->At(W,T,Feet.X,Feet.Y,Island->RegionalProfiles());
            if (!Plot || !Sole) return false;
            UE_LOG(LogTemp,Display,TEXT("CANOPY_STOP digest=%08x snapshot=%016llx survey=%u reverse=%d stop=%u vertex=%u x=%d y=%d class=%u density=%.6f release=%.6f ground=%.6f spruce=%.6f mature=%.6f young=%.6f sapling=%.6f opening=%.6f dated=%d soleClass=%u soleDensity=%.6f"),
                Path.Digest,uint64(T.Snapshot()),unsigned(Path.Area),int(Reverse),Stop,Vertex,Q.X,Q.Y,
                unsigned(Plot->Kind),Plot->Density,LivingCanopy::Release(*Plot),Plot->Understory,
                Plot->Evergreen,Plot->Mature,Plot->Young,Plot->Sapling,Plot->Opening,int(Plot->Dated),
                unsigned(Sole->Kind),Sole->Density);
        }
        const auto Lead=std::max_element(C->Weights.begin(),C->Weights.end());
        bool Witness=false;
#if __has_include("../../Landscape/FloorStation.h")
        Witness=Living::FloorRelief::Measure(*Island.Get(),Path,Stop);
#endif
        UE_LOG(LogTemp,Display,TEXT("V15_STOP digest=%08x survey=%u reverse=%d stop=%u vertex=%u x=%.3f y=%.3f feet=%.3f yaw=%.2f lead=%u weight=%.4f ageModel=%.4f damageModel=%.4f shade=%.4f projected=NA duff=%.4f moss=%.4f windTarget=%.4f surfFarTarget=%.4f vale=%d grouped=%d"),
            Path.Digest,unsigned(Path.Area),int(Reverse),Stop,Vertex,Feet.X,Feet.Y,Feet.Z,
            Controller->GetControlRotation().Yaw,unsigned(Lead-C->Weights.begin()),*Lead,C->Age,C->Disturbance,
            G->Shade,G->Duff,G->Moss,L->Audio.GroundWind,L->Audio.DistantSurf,int(Witness),int(Grouped));
        if (Wildwood::ReviewLayer(TEXT("WoodlandFloorWitness")) && !Witness) return false;
        if (Wildwood::ReviewLayer(TEXT("WoodlandWalkShots")))
        {
            if (!Controller->PlayerCameraManager || FScreenshotRequest::IsScreenshotRequested()) return false;
            FVector Eye;
            FRotator Look;
            Controller->GetPlayerViewPoint(Eye,Look);
            const FVector Local=Origin.InverseTransformPosition(Eye);
            UE_LOG(LogTemp,Display,TEXT("V15_VIEW stop=%u xyz_cm=%.2f,%.2f,%.2f direction=%.3f,%.3f fov=%.3f"),
                Stop,Local.X,Local.Y,Local.Z,Look.Pitch,Look.Yaw,double(Controller->PlayerCameraManager->GetFOVAngle()));
            if (!Wildwood::ReviewLayer(TEXT("CanopyPace"))) FScreenshotRequest::RequestScreenshot(false);
        }
        ++Visits;
        return true;
    }

    // Null continues. Any non-null result tears down both delegates.
    const TCHAR* Step(float Delta)
    {
        if (!World.IsValid() || !Island.IsValid() || !Controller.IsValid() || !Pawn.IsValid() ||
            Pawn->GetWorld()!=World.Get() || Island->GetWorld()!=World.Get() ||
            Controller->GetCharacter()!=Pawn.Get() || Controller->GetViewTarget()!=Pawn.Get() ||
            Controller->IsMoveInputIgnored() || !Pawn->InputEnabled() || !Island->Ready ||
            Island->WorldId!=Identity || Island->Digest!=Path.Digest || Island->Recipe.ForestVersion!=2 ||
            !Origin.Equals(Island->GetActorTransform(),.001)) return TEXT("ownership");
        const auto* W=Island->ReadyValley();
        const auto* T=Island->ReadyCanopy();
        const auto* Cap=Pawn->GetCapsuleComponent();
        auto* Move=Pawn->GetCharacterMovement();
        if (!W || !T || !Traverse::Signed(*W,*T) || T->Snapshot()!=Path.Parents ||
            !Cap || !Move || !Cap->IsQueryCollisionEnabled() || !Pawn->GetActorEnableCollision() ||
            Radius!=Cap->GetScaledCapsuleRadius() || Half!=Cap->GetScaledCapsuleHalfHeight())
            return TEXT("changed");
        Time+=Delta;
        if (Time>60.+Count()*8.) return TEXT("timeout");
        const double Clock=World->GetTimeSeconds();
        if (!Placed)
        {
            for (int I=0;I<16 && SampleIndex<=Count()*16;++I,++SampleIndex)
                if (!Probe(Clock)) return TEXT("preflight");
            if (SampleIndex<=Count()*16) return nullptr;
            if (!Move->IsMovingOnGround() || Move->Velocity.Size()>1.) return TEXT("setup-moving");
            if (!Pawn->TeleportTo(Start,Pawn->GetActorRotation(),false,false) ||
                !Pawn->GetActorLocation().Equals(Start,.5)) return TEXT("setup");
            Placed=true;
            ProgressTime=Time;
            UE_LOG(LogTemp,Display,TEXT("V15_READY probes=%u radius=%.2f half=%.2f"),SampleIndex,Radius,Half);
            return nullptr;
        }

        const FVector Center=Pawn->GetActorLocation();
        const FVector Feet=Origin.InverseTransformPosition(Center-FVector(0,0,Half))*.01;
        const auto& Contact=Move->CurrentFloor;
        if (!Move->IsMovingOnGround() || !Contact.IsWalkableFloor() || !Ground(Contact.HitResult) ||
            Island->WaterAt(Center,Clock).Valid) return TEXT("footing");
        if (Time-ProgressTime>7.) return TEXT("stalled");
        if (Pending)
        {
            const auto& Q=Path.Path[Path.Stations[unsigned(*Pending)]];
            if (std::hypot(Feet.X-Q.X,Feet.Y-Q.Y)>.30 || std::abs(Feet.Z-Q.GroundM)>.35)
                return TEXT("drift");
            if (Bearing)
            {
                // Look around from the same first-person eye, then
                // restore the incoming heading before releasing movement.
                if (Move->Velocity.Size()>=1.) return TEXT("view-motion");
                FRotator Aim=BearingToTarget();
                if (Bearing==1) Aim.Pitch=88.;
                else if (Bearing<5) Aim.Yaw+=90.*(Bearing-1);
                else if (LightPair && (Bearing==5 || Bearing==6))
                {
                    if (!DayKey.IsValid()) return TEXT("day-key");
                    Aim=(-DayKey->GetForwardVector()).Rotation();
                    // Same elevation, opposite azimuth. Compare the two bright
                    // canopy edges without tipping the second view into the soil.
                    if (Bearing==6) Aim.Yaw+=180.;
                }
                Aim.Normalize();
                Controller->SetControlRotation(Aim);
                // A single extra second under the initial crown for a 24 Hz motion comparison.
                // Keep the same view and all live floor tests until the scheduled still.
                const bool HoldCrown=Bearing==1 && unsigned(*Pending)==0 && !Reverse &&
                    Wildwood::ReviewLayer(TEXT("CanopyReel"));
                if (Time-TurnStart<(HoldCrown ? 1.375 : .375) || FScreenshotRequest::IsScreenshotRequested()) return nullptr;
                FVector Eye;
                FRotator Actual;
                Controller->GetPlayerViewPoint(Eye,Actual);
                if (!Actual.Equals(Aim,1.5f)) return nullptr;
                if (FVector::Dist(Center,ReferenceCenter)>1. ||
                    FVector::Dist(FacingOffset(Eye,Center,Actual.Yaw),ReferenceEye)>3.)
                    return TEXT("view-origin");
                if (LightPair && (Bearing==1 || Bearing==5 || Bearing==6) &&
                    !Living::CanopyWalk::LogLight(*Island.Get(),Path,unsigned(*Pending),Bearing,Reverse,
                        Feet,Eye,Actual,DayKey.Get())) return TEXT("day-receipt");
                if (Bearing<(LightPair ? 7u : 5u))
                {
                    const FVector Local=Origin.InverseTransformPosition(Eye);
                    UE_LOG(LogTemp,Display,TEXT("DEEP_VIEW stop=%u view=%u xyz_cm=%.2f,%.2f,%.2f direction=%.3f,%.3f fov=%.3f"),
                        unsigned(*Pending),Bearing,Local.X,Local.Y,Local.Z,Actual.Pitch,Actual.Yaw,double(Controller->PlayerCameraManager->GetFOVAngle()));
                    if (!Wildwood::ReviewLayer(TEXT("CanopyPace"))) FScreenshotRequest::RequestScreenshot(false);
                    ++Bearing;
                    TurnStart=Time;
                    return nullptr;
                }
                Bearing=0;
                Pending.reset();
                ProgressTime=Time;
                if (Done) return Visits==Traverse::Stops ? TEXT("complete") : TEXT("missed");
                return nullptr;
            }
            // Finish the preceding turn during the dwell. At the final stop
            // Target still describes the last incoming segment.
            const FRotator Look=BearingToTarget();
            Controller->SetControlRotation(FMath::RInterpConstantTo(
                Controller->GetControlRotation(),Look,Delta,135.f));
            const bool Still=Move->Velocity.Size()<1. && Controller->GetControlRotation().Equals(Look,1.f);
            if (Recording && !Still) return TEXT("audio-motion");
            Settled=Still ? Settled+Delta : 0.;
            if (Settled<1.) return nullptr;
            if (Listen)
            {
                if (!Recording)
                {
                    RecordStart=ProgressTime=Time;
                    UAudioMixerBlueprintLibrary::StartRecordingOutput(Controller.Get(),6.f);
                    Recording=true;
                    return nullptr;
                }
                if (Time-RecordStart<5.) return nullptr;
                if (Time-RecordStart>5.25) return TEXT("audio-clock");
            }
            if (!Observe(Feet,Clock)) return TEXT("station");
            FinishAudio(true);
            if (Panorama)
            {
                FRotator Initial;
                FVector Eye;
                Controller->GetPlayerViewPoint(Eye,Initial);
                ReferenceCenter=Center;
                ReferenceEye=FacingOffset(Eye,Center,Initial.Yaw);
                if (ReferenceEye.Size2D()>33. || FMath::Abs(ReferenceEye.Z-64.)>3.)
                    return TEXT("first-person");
                Bearing=1;
                TurnStart=ProgressTime=Time;
                return nullptr;
            }
            Pending.reset();
            ProgressTime=Time;
            if (Done) return Visits==Traverse::Stops ? TEXT("complete") : TEXT("missed");
            return nullptr;
        }
        const auto G=Guide.Step(Path,Path.Parents,Feet.X,Feet.Y,Feet.Z,true);
        if (!G) return TEXT("corridor");
        if (G->RemainingM<Best-.03)
        {
            Best=G->RemainingM;
            ProgressTime=Time;
        }
        if (!G->Finished && (!Started || Target!=G->Target))
        {
            Started=true;
            Target=G->Target;
            UE_LOG(LogTemp,Display,TEXT("V15_EDGE to=%u t=%.3f x=%.3f y=%.3f feet=%.3f"),
                Target,Time,Feet.X,Feet.Y,Feet.Z);
        }
        const FVector Aim=Origin.TransformVectorNoScale(FVector(G->East,G->North,0.));
        if (!G->Finished)
        {
            const FRotator Look=BearingToTarget();
            Controller->SetControlRotation(Visits ? FMath::RInterpConstantTo(
                Controller->GetControlRotation(),Look,Delta,135.f) : Look);
        }
        if (G->Reached)
        {
            Pending=G->Reached;
            Done=G->Finished;
            Settled=0.;
            return nullptr;
        }
        // Ease into the turn using normal movement input. Never set the
        // speed, velocity, floor, collision state or position after setup.
        const auto& Q=Path.Path[Target];
        const double Distance=std::hypot(Feet.X-Q.X,Feet.Y-Q.Y);
        Pawn->AddMovementInput(Aim,float(std::clamp(.48*Distance,.15,.64)));
        return nullptr;
    }

    void End(const TCHAR* Why)
    {
        FinishAudio(false);
        FWorldDelegates::OnWorldPostActorTick.Remove(TickHandle);
        FWorldDelegates::OnWorldCleanup.Remove(CleanupHandle);
        UE_LOG(LogTemp,Display,TEXT("V15_END digest=%08x survey=%u reverse=%d result=%s probe=%u target=%u visits=%u t=%.3f"),
            Path.Digest,unsigned(Path.Area),int(Reverse),Why,SampleIndex,Target,Visits,Time);
    }
};

inline bool Begin(APlayerController& PC,AIsland& Island,const FString& Command)
{
    static TWeakPtr<Trial> Current;
    if (!IsInGameThread() || !Wildwood::ReviewLayer(TEXT("WoodlandSample")) ||
        !Wildwood::ReviewLayer(TEXT("VerdantRoam")) || !Wildwood::ReviewLayer(TEXT("BookRoute")) ||
        PC.GetWorld()!=Island.GetWorld() || PC.GetNetMode()!=NM_Standalone || !PC.IsLocalController() ||
        !Island.HasAuthority() || !Island.IsWildwood()) return false;
    if (auto Existing=Current.Pin())
    {
        if (Command!=TEXT("V15Cancel") || Existing->Controller.Get()!=&PC) return false;
        Existing->End(TEXT("cancelled"));
        return true;
    }
    const bool Back=Command.EndsWith(TEXT("Reverse"));
    const unsigned Arm=Command==(Back ? TEXT("V15CanopyAReverse") : TEXT("V15CanopyA")) ? 1u :
        Command==(Back ? TEXT("V15CanopyBReverse") : TEXT("V15CanopyB")) ? 2u :
        Command==(Back ? TEXT("V15CanopyCReverse") : TEXT("V15CanopyC")) ? 3u :
        Command==(Back ? TEXT("V15CanopyDReverse") : TEXT("V15CanopyD")) ? 4u :
        Command==(Back ? TEXT("V15CanopyCheckReverse") : TEXT("V15CanopyCheck")) ? 5u :
        Command==(Back ? TEXT("V15CanopyWestReverse") : TEXT("V15CanopyWest")) ? 6u :
        Command==(Back ? TEXT("V15CanopyBendReverse") : TEXT("V15CanopyBend")) ? 7u : 0u;
    const auto* Slice=Living::CanopyWalk::Find(Arm,Island.Digest);
    if (Arm && (!Slice || !Wildwood::ReviewLayer(TEXT("LivingCanopyWalk")) ||
        Wildwood::ReviewLayer(TEXT("V15Listen")))) return false;
    const bool Hold=Slice ? Slice->Area==Traverse::Survey::Holdout :
        Command==(Back ? TEXT("V15HoldoutReverse") : TEXT("V15Holdout"));
    using Traverse::Bypass;
    const auto Side=Slice ? Slice->Side :
        Command==(Back ? TEXT("V15PrimaryShelfReverse") : TEXT("V15PrimaryShelf")) ? Bypass::Shelf :
        Command==(Back ? TEXT("V15PrimaryNorthReverse") : TEXT("V15PrimaryNorth")) ? Bypass::North :
        Command==(Back ? TEXT("V15PrimarySouthReverse") : TEXT("V15PrimarySouth")) ? Bypass::South : Bypass::None;
    if (!Slice && !Hold && Side==Bypass::None && Command!=(Back ? TEXT("V15PrimaryReverse") : TEXT("V15Primary"))) return false;
    auto* Walker=PC.GetCharacter();
    const auto* Cap=Walker ? Walker->GetCapsuleComponent() : nullptr;
    const auto* W=Island.ReadyValley();
    const auto* T=Island.ReadyCanopy();
    if (!Cap || !W || !T || !Traverse::Signed(*W,*T) || PC.GetViewTarget()!=Walker ||
        !Island.WorldId.IsValid() || Island.Recipe.Version!=8 || Island.Recipe.ForestVersion!=2 ||
        Cap->GetScaledCapsuleRadius()>44.01f || !Island.GetActorScale3D().Equals(FVector::OneVector,.001) ||
        !Island.GetActorUpVector().Equals(FVector::UpVector,.001)) return false;
    const auto Area=Hold ? Traverse::Survey::Holdout : Traverse::Survey::Primary;
    Traverse::Inspection Check;
    auto Route=Arm>=6 ? Living::CanopyWalk::West(*W,*T,Arm) :
        Side==Bypass::None ? Traverse::Replay(*W,*T,Area) : Traverse::Pinch(*W,*T,Side,Check);
    if (Side!=Bypass::None)
        UE_LOG(LogTemp,Display,TEXT("V15_PINCH side=%u veto=%u x=%.2f y=%.2f maxGrade=%.5f"),
            unsigned(Side),unsigned(Check.Why),Check.X,Check.Y,Check.MaxGrade);
    if (!Route || Route->Path.size()<2) return false;
    if (Slice)
    {
        if (!Living::CanopyWalk::Select(*Slice,*W,*T,*Route)) return false;
        UE_LOG(LogTemp,Display,TEXT("LL_CROSS arm=%u digest=%08x first=%u last=%u reverse=%d treatment=%d"),
            Arm,Route->Digest,Slice->First,Slice->First+unsigned(Route->Path.size())-1,int(Back),
            int(FParse::Param(FCommandLine::Get(),TEXT("ShoulderCanopy")) ?
                (FParse::Param(FCommandLine::Get(),TEXT("SugarLiftCanopy")) ? 6 : 5) :
                FParse::Param(FCommandLine::Get(),TEXT("PalmateCanopy")) ? 4 :
                FParse::Param(FCommandLine::Get(),TEXT("SugarLiftCanopy")) ? 3 : FParse::Param(FCommandLine::Get(),TEXT("MantleCanopy")) ? 2 : FParse::Param(FCommandLine::Get(),TEXT("LivingCanopy"))));
    }
    auto State=MakeShared<Trial>(Back);
    State->Side=Side;
    State->Panorama=Wildwood::ReviewLayer(TEXT("WoodlandWalkShots")) &&
        Wildwood::ReviewLayer(TEXT("DeepwoodWalk"));
    if (Slice && Wildwood::ReviewLayer(TEXT("CanopyWalkLight")))
    {
        if (!State->Panorama || Island.Digest!=0x845b1ddbu ||
            (Wildwood::ReviewLayer(TEXT("CanopyDepth")) && !Wildwood::ReviewLayer(TEXT("CanopySight"))))
            return false;
        State->DayKey=Living::CanopyWalk::Day(PC.GetWorld());
        if (!State->DayKey.IsValid()) return false;
        State->LightPair=true;
    }
    State->Listen=Wildwood::ReviewLayer(TEXT("V15Listen"));
    if (State->Listen && (Wildwood::ReviewLayer(TEXT("UnderbrushWalk")) ||
        UAudioMixerBlueprintLibrary::GetAudioDeviceRenderMode(&PC)!=EAudioDeviceRenderMode::Deterministic))
        return false;
    State->Controller=&PC;
    State->Island=&Island;
    State->World=PC.GetWorld();
    State->Identity=Island.WorldId;
    State->Origin=Island.GetActorTransform();
    State->Pawn=Walker;
    State->Radius=Cap->GetScaledCapsuleRadius();
    State->Half=Cap->GetScaledCapsuleHalfHeight();
    State->Path=std::move(*Route);
    Current=State;
    State->CleanupHandle=FWorldDelegates::OnWorldCleanup.AddLambda([State](UWorld* World,bool,bool)
    {
        if (!State->World.IsValid() || World==State->World.Get()) { auto HoldState=State; HoldState->End(TEXT("cleanup")); }
    });
    State->TickHandle=FWorldDelegates::OnWorldPostActorTick.AddLambda([State](UWorld* World,ELevelTick Mode,float Delta)
    {
        if (!State->World.IsValid()) { auto HoldState=State; HoldState->End(TEXT("expired")); return; }
        if (World!=State->World.Get() || Mode==LEVELTICK_PauseTick || !(Delta>0.f) || World->IsPaused()) return;
        auto HoldState=State;
        if (const auto* Why=HoldState->Step(Delta)) HoldState->End(Why);
    });
    UE_LOG(LogTemp,Display,TEXT("V15_BEGIN digest=%08x parents=%016llx survey=%u reverse=%d metres=%u side=%u"),
        State->Path.Digest,(unsigned long long)State->Path.Parents,unsigned(Area),int(Back),State->Count()*4,unsigned(Side));
    return true;
}
}
#endif
