#if WITH_EDITOR
#include "../FreeGazeCamera.h"
#include "../GazeProjection.h"
#include "../../Horizon.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "SceneView.h"
#include "../../UI/WayfinderHUD.h"
#include "../../UI/WayfinderLens.h"
#include "../../UI/WayfinderPreferences.h"
#include "Engine/LocalPlayer.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include <limits>

namespace FreeGazeProbe
{
// Normal requests use existing components as identities. The teardown case
// destroys only its own transient scene component.
static bool Check(UFreeGazeCamera& Camera, ACharacter& Pawn, const FString& Step)
{
    auto* Owner = Pawn.GetCapsuleComponent();
    auto* Other = Pawn.GetCharacterMovement();
    auto& Token = Camera.ProbeToken;
    FGazeView Eye;
    FGazeRequest Spec;
    Spec.HorizontalFov = 36.f;
    Spec.FocusCm = 270.f;
    Spec.FStop = 4.f;
    Spec.SensorMm = 36.f;
    Spec.ExposureEV = 1.f;
    Spec.Kelvin = 5600.f;
    if (Step==TEXT("stepControl") || Step==TEXT("stepLive"))
    {
        const bool Control=FParse::Param(FCommandLine::Get(),TEXT("GazeStepControl"));
        if (!FParse::Param(FCommandLine::Get(),TEXT("GazeCrossing")) ||
            Pawn.GetWorld()->GetNetMode()!=NM_Standalone || Control!=(Step==TEXT("stepControl"))) return false;
        Camera.bProbeDryStep=Control;
        return true;
    }
    // Use the normal remapped key and release path. Input.-key flushes
    // the other pressed keys and cannot represent a held Alt+W chord.
    if (Step==TEXT("walkDown") || Step==TEXT("walkUp") ||
        Step==TEXT("lookDown") || Step==TEXT("lookUp") ||
        Step==TEXT("viewDown") || Step==TEXT("viewUp"))
    {
        auto* Controller=Cast<AHorizonController>(Pawn.GetController());
        if (!Controller || !Controller->IsLocalController() || Controller->GetViewTarget()!=&Pawn ||
            Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeHeldSwitch"))) return false;
        const FKey Action=Step.StartsWith(TEXT("view")) ? EKeys::V :
            (Step.StartsWith(TEXT("walk")) ? EKeys::W : EKeys::LeftAlt);
        const bool Down=Step.EndsWith(TEXT("Down"));
        if (Controller->IsInputKeyDown(Action)==Down) return false;
        Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Controller->BoundKey(Action),
            Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        return true;
    }
    if (Step==TEXT("heldSwitch"))
    {
        FGazeIntent Look;
        FreeGaze::FViewPair Pair;
        if (Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeHeldSwitch")) ||
            !Camera.ReadFrusta(Look,Pair) || Pair.Cut || !Pair.Predicted.Frustum.Valid ||
            Look.bEquipment || Look.Predicted.Rotation.ContainsNaN()) return false;
        const double Offset=FRotator::NormalizeAxis(Look.Predicted.Rotation.Yaw-Pawn.GetControlRotation().Yaw);
        const auto* Controller=Cast<APlayerController>(Pawn.GetController());
        if (!Controller || !Controller->IsInputKeyDown(EKeys::W)) return false;
        UE_LOG(LogTemp,Display,TEXT("GAZE_SWITCH_PREVIEW eye=%.5f yaw=%.5f alt=%d balance=%.5f"),
            Look.EyeWeight,Offset,int32(Controller->IsInputKeyDown(EKeys::LeftAlt)),Camera.ProbeStrideBalance());
        return true;
    }
    if (Step==TEXT("restAhead") || Step==TEXT("glanceAhead"))
    {
        FGazeIntent Look;
        FreeGaze::FViewPair Pair;
        if (Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),Step==TEXT("restAhead") ? TEXT("GazeRest") : TEXT("GazeGlance")) ||
            !Camera.ReadFrusta(Look,Pair) || Pair.Cut || !Pair.Predicted.Frustum.Valid) return false;
        const auto& Next=Look.Predicted;
        const double Yaw=FRotator::NormalizeAxis(Next.Rotation.Yaw-Pawn.GetControlRotation().Yaw);
        if (Step==TEXT("glanceAhead"))
        {
            FRotator Observation(1.,1.,1.);
            const bool Held=Camera.ReadHeldObservation(Pawn,Observation);
            const double Offset=Held ? FRotator::NormalizeAxis(Observation.Yaw-Pawn.GetControlRotation().Yaw) : 0.;
            UE_LOG(LogTemp,Display,TEXT("GAZE_GLANCE_HELD valid=%d yaw=%.4f pitch=%.4f"),
                int32(Held),Offset,Observation.Pitch);
            if (!Held && !Observation.IsZero()) return false;
            if (Held && (FMath::Abs(Offset)>82.01 || Observation.Roll!=0. || Observation.ContainsNaN())) return false;
            UE_LOG(LogTemp,Display,TEXT("GAZE_GLANCE_AHEAD yaw=%.4f pitch=%.4f"),Yaw,Next.Rotation.Pitch);
            return FMath::Abs(Yaw)<=82.01 && FMath::Abs(Next.Rotation.Pitch)<90.;
        }
        UE_LOG(LogTemp,Display,TEXT("GAZE_REST_AHEAD yaw=%.4f z=%.4f roll=%.4f"),
            Yaw,Next.Location.Z-Pawn.GetActorLocation().Z,Next.Rotation.Roll);
        return FMath::Abs(Yaw)<82.01;
    }
    if (Step==TEXT("restBinocular") || Step==TEXT("restScope") || Step==TEXT("restStow"))
    {
        if (Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeRest"))) return false;
        Spec.HorizontalFov=18.f;
        if (Step==TEXT("restBinocular"))
        {
            FGazeToken Foreign;
            return Camera.Request(Owner,Spec,Token)==EGazePhase::Accepted &&
                Camera.Request(Other,Spec,Foreign)==EGazePhase::Rejected &&
                !Camera.Release(Other,Token);
        }
        const bool Switch=Step==TEXT("restScope");
        if (Camera.Observe(Owner,Token,Eye)!=EGazePhase::Ready || Eye.bObstructed ||
            FMath::Abs(Eye.Rotation.Roll)>.01 || Eye.HorizontalFov!=(Switch ? 18.f : 7.f)) return false;
        if (Switch)
        {
            Spec.HorizontalFov=7.f;
            return Camera.Update(Owner,Token,Spec) && Camera.Observe(Owner,Token,Eye)==EGazePhase::Accepted;
        }
        return Camera.Release(Owner,Token) && !Camera.Update(Owner,Token,Spec) &&
            Camera.Observe(Owner,Token,Eye)==EGazePhase::Rejected;
    }
    if (Step==TEXT("passage") || Step==TEXT("seatFloor"))
    {
        // ExplorerCourse now skips the fitted character. Use disposable
        // collision in the ordinary solo PIE world, away from the island.
        UWorld* World=Pawn.GetWorld();
        const bool Passage=Step==TEXT("passage");
        if (World->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),Passage ? TEXT("GazePassage") : TEXT("GazeSeat")) ||
            FParse::Param(FCommandLine::Get(),TEXT("ExplorerCourse"))) return false;
        static TWeakObjectPtr<UWorld> Prepared;
        if (Prepared.Get()==World) return false;
        Prepared=World;
        const auto Box=[World](FVector Centre,FVector Size)
        {
            FActorSpawnParameters Params;
            Params.ObjectFlags|=RF_Transient;
            AActor* Block=World->SpawnActor<AActor>(Params);
            if (!Block) return false;
            Block->Tags.Add(TEXT("GazeFixture"));
            auto* Shape=NewObject<UBoxComponent>(Block,NAME_None,RF_Transient);
            Block->SetRootComponent(Shape);
            Shape->InitBoxExtent(Size*.5);
            Shape->SetGenerateOverlapEvents(false);
            Shape->SetCanEverAffectNavigation(false);
            Shape->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            Shape->SetWorldLocation(Centre+FVector(0.,18000.,16000.));
            Shape->RegisterComponent();
            return Shape->IsRegistered() && Shape->IsQueryCollisionEnabled();
        };
        if (!Box({2000.,0.,-25.},{5000.,1600.,50.})) return false;
        return !Passage || (Box({-160.,0.,150.},{40.,1600.,300.}) &&
                            Box({50.,-72.,100.},{370.,8.,200.}) &&
                            Box({50.,72.,100.},{370.,8.,200.}) &&
                            Box({50.,0.,210.},{370.,152.,20.}));
    }
    if (Step.StartsWith(TEXT("crown")))
    {
        // Only in the private fixture. Drive the same camera property as
        // ordinary play without changing the defaults or stored profile.
        auto* PC=Cast<AHorizonController>(Pawn.GetController());
        if (!PC || Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeSteps")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeCrown"))) return false;
        for (const int32 Length : {325,270,225,190,150})
        {
            if (Step==FString::Printf(TEXT("crown%d"),Length))
            {
                PC->FollowDistance=float(Length);
                return true;
            }
        }
        return false;
    }
    if (Step==TEXT("trailAhead"))
    {
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        if (!Camera.ReadFrusta(Intent,Views) || Views.Cut || Intent.Current.bObstructed ||
            Intent.bEquipment || Intent.EyeWeight!=0.f || !Views.Predicted.Frustum.Valid) return false;
        const FVector P=Intent.Predicted.Location;
        UE_LOG(LogTemp,Display,TEXT("GAZE_TRAIL_AHEAD %.5f %.5f %.5f"),P.X,P.Y,P.Z);
        return true;
    }
    if (Step==TEXT("steady") || Step==TEXT("natural") || Step==TEXT("full") ||
        Step==TEXT("trail") || Step==TEXT("rigid"))
    {
        if (Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeSteps"))) return false;
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        const auto* Profile = PC && PC->GetLocalPlayer() ? PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>() : nullptr;
        if (!Profile || Profile->Options.ReducedMotion ||
            Profile->Options.Encode()!=FWayfinderOptions{}.Encode()) return false;
        if (Camera.HeadMotion!=.75f || Camera.Breathing!=.5f || Camera.Landing!=.75f ||
            Camera.EyeFov!=0.f) return false;
        UE_LOG(LogTemp,Display,TEXT("GAZE_STRIDE v8 profile=%s"),*Step);
        if (Step==TEXT("natural") && FParse::Param(FCommandLine::Get(),TEXT("GazeNoSway")))
        {
            auto Tuning=Profile->Options.Gaze;
            Tuning.SwayPercent=Tuning.AccelPercent=Tuning.RotationPercent=0;
            return Camera.ApplyOptions(Tuning);
        }
        if (Step==TEXT("trail"))
            UE_LOG(LogTemp,Display,TEXT("GAZE_HUMAN_FOLLOW enabled"));
        if (Step==TEXT("natural") || Step==TEXT("trail")) return true;
        if (Step==TEXT("rigid")) { Camera.bProbeFixedShoulder=true; return true; }
        if (Step==TEXT("full"))
        {
            auto Tuning=Profile->Options.Gaze;
            Tuning.BobPercent=Tuning.BreathPercent=Tuning.LandingPercent=100;
            Tuning.RunPercent=Tuning.SwayPercent=Tuning.AccelPercent=100;
            return Camera.ApplyOptions(Tuning);
        }
        auto Still = Profile->Options.Gaze;
        Still.BobPercent = Still.BreathPercent = Still.LandingPercent = 0;
        Still.RunPercent=Still.SwayPercent=Still.AccelPercent=Still.RotationPercent=0;
        return Camera.ApplyOptions(Still);
    }
    if (Step==TEXT("motion") || Step==TEXT("reduce") || Step==TEXT("resume"))
    {
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        auto* Profile = PC && PC->GetLocalPlayer() ? PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>() : nullptr;
        if (!Profile || Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeMotion"))) return false;
        // Fitted solo PIE only. Leave the player's saved profile untouched.
        FreeGaze::FCameraOptions Tuning;
        Tuning.BobPercent = Tuning.BreathPercent = Tuning.LandingPercent = 100;
        Tuning.RunPercent=Tuning.SwayPercent=Tuning.AccelPercent=100;
        Tuning.EyeDegrees = 76;
        Tuning.SprintFov = 4;
        if (!Camera.ApplyOptions(Tuning)) return false;
        // Reject the entire draft, even if the first field was valid.
        Tuning.Shoulder = -22;
        Tuning.Recenter = 3;
        if (Camera.ApplyOptions(Tuning) || Camera.ShoulderCm!=22.f ||
            Camera.RecenterRate!=14.f || Camera.EyeFov!=76.f) return false;
        Profile->Options.FieldOfView = Step==TEXT("resume") ? 110 : 0;
        Profile->Options.ReducedMotion = Step==TEXT("reduce");
        return true;
    }
    if (Step==TEXT("finder") || Step==TEXT("close"))
    {
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        auto* Hud = PC ? Cast<AWayfinderHUD>(PC->GetHUD()) : nullptr;
        auto* Lens = Hud ? Cast<UWayfinderLens>(PC->PlayerCameraManager->FindCameraModifierByClass(UWayfinderLens::StaticClass())) : nullptr;
        if (!Lens) return false;
        if (Step==TEXT("finder"))
        {
            Hud->OpenFieldMenu();
            if (!Hud->IsFieldMenuOpen()) return false;
            Hud->Viewfinder(true);
            Lens->Pan=17.f;
            Lens->Angle=42;
            return Lens->Photographing && Camera.Observe(Owner,Token,Eye)==EGazePhase::Rejected;
        }
        Hud->Viewfinder(false);
        Hud->CloseFieldMenu();
        return !Hud->IsFieldMenuOpen() && !Lens->Photographing && !Camera.Release(Owner,Token);
    }
    if (Step==TEXT("draft") || Step==TEXT("defaults"))
    {
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        auto* Profile = PC && PC->GetLocalPlayer() ? PC->GetLocalPlayer()->GetSubsystem<UWayfinderPreferences>() : nullptr;
        if (!Profile || !Profile->Directory().Contains(TEXT("-PIE")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeSettings"))) return false;
        FWayfinderOptions Next;
        FWayfinderOptions Draft;
        Draft.Distance=70;
        Draft.ReducedMotion=true;
        Draft.FieldOfView=74;
        Draft.Blur=0;
        Draft.Gaze.EyeDegrees=74;
        Draft.Gaze.Shoulder=-22;
        Draft.Gaze.BreathPercent=25;
        Draft.Gaze.BlendMs=600;
        Draft.Gaze.Vertical=0;
        Draft.Gaze.Recenter=2;
        auto& Files = IFileManager::Get();
        if (Step==TEXT("draft"))
        {
            if (Files.FileExists(*(Profile->Directory()/TEXT("Interface.v8.txt"))) ||
                Files.FileExists(*(Profile->Directory()/TEXT("Interface.v7.txt"))) ||
                Files.FileExists(*(Profile->Directory()/TEXT("Interface.v6.txt"))) ||
                Files.FileExists(*(Profile->Directory()/TEXT("Interface.v5.txt"))) ||
                Files.FileExists(*(Profile->Directory()/TEXT("Interface.txt"))) ||
                Profile->Options.Encode()!=Next.Encode()) return false;
            FWayfinderOptions Bad = Draft;
            Bad.Gaze.EyeDegrees=64;
            if (Profile->Apply(Bad) || Profile->Options.Encode()!=Next.Encode()) return false;
            Bad=Draft;
            Bad.FieldOfView=120;
            if (Profile->Apply(Bad) || Profile->Options.Encode()!=Next.Encode()) return false;
            Next=Draft;
        }
        else if (Profile->Options.Encode()!=Draft.Encode() || Camera.EyeFov!=74.f ||
                 Camera.VerticalRate!=0.f || Camera.RecenterRate!=10.f || Camera.HorizontalRate!=22.f ||
                 Camera.ShoulderCm!=-22.f || !FMath::IsNearlyEqual(Camera.SwitchSeconds,.6f) ||
                 !FMath::IsNearlyEqual(Camera.Breathing,.25f)) return false;
        if (!Profile->Apply(Next)) return false;
        Profile->ReadProfile();
        return Profile->Options.Encode()==Next.Encode();
    }
    if (Step==TEXT("attach") || Step==TEXT("detach"))
    {
        if (Pawn.GetWorld()->GetNetMode()!=NM_Standalone) return false;
        // An empty scene component exercises real UObject retirement between a
        // camera update and a consumer read, without touching any fitted parts.
        static TWeakObjectPtr<USceneComponent> Temporary;
        if (Step==TEXT("attach"))
        {
            if (Temporary.IsValid()) return false;
            auto* Part = NewObject<USceneComponent>(&Pawn,NAME_None,RF_Transient);
            Part->SetupAttachment(Pawn.GetRootComponent());
            Part->RegisterComponent();
            if (Camera.Request(Part,Spec,Token)!=EGazePhase::Accepted)
            {
                Part->DestroyComponent();
                return false;
            }
            Temporary = Part;
            return true;
        }
        auto* Part = Temporary.Get();
        if (!Part || Part->GetOwner()!=&Pawn) return false;
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        const bool Valid = Camera.Observe(Part,Token,Eye)==EGazePhase::Ready &&
            Eye.HorizontalFov==36.f && Camera.ReadFrusta(Intent,Views) && Intent.bEquipment;
        Part->DestroyComponent();
        return Valid && !Temporary.IsValid() &&
            Camera.Observe(Part,Token,Eye)==EGazePhase::Rejected && Eye.Frame==0 &&
            Eye.HorizontalFov==0.f && !Camera.Update(Part,Token,Spec) &&
            !Camera.Release(Part,Token) && !Camera.ReadFrusta(Intent,Views) &&
            !Intent.bEquipment && !Views.Current.Frustum.Valid && !Views.Predicted.Frustum.Valid;
    }
    if (Step==TEXT("turnPrediction"))
    {
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        if (!FParse::Param(FCommandLine::Get(),TEXT("GazeTurn")) ||
            !Camera.ReadFrusta(Intent,Views) || !Intent.bEquipment || Views.Cut ||
            Intent.Current.bObstructed || Camera.Observe(Owner,Token,Eye)==EGazePhase::Rejected) return false;
        const auto& Preview=Camera.ProbePreview;
        const double Error=FVector::Distance(Preview.Location,Eye.Location);
        const FRotator Delta=(Preview.Rotation-Eye.Rotation).GetNormalized();
        const double Angle=FMath::Abs(Delta.Yaw)+FMath::Abs(Delta.Pitch);
        UE_LOG(LogTemp,Display,TEXT("GAZE_TURN_PREDICT cm=%.5f deg=%.5f fov=%.5f"),
            Error,Angle,FMath::Abs(Preview.HorizontalFov-Eye.HorizontalFov));
        return Preview.Frame>0 && Error<.25 && Angle<.02 &&
            FMath::IsNearlyEqual(Preview.HorizontalFov,Eye.HorizontalFov,.02f);
    }
    if (Step==TEXT("turning") || Step==TEXT("aligned"))
    {
        auto* PC=Cast<APlayerController>(Pawn.GetController());
        if (!PC || !FParse::Param(FCommandLine::Get(),TEXT("GazeTurn"))) return false;
        const bool Done=Step==TEXT("aligned");
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        const auto State=Camera.Observe(Owner,Token,Eye);
        if (!Camera.ReadFrusta(Intent,Views) || !Intent.bEquipment || Views.Cut ||
            Intent.Current.bObstructed || !Views.Current.Frustum.Valid || !Views.Predicted.Frustum.Valid)
            return false;
        const double Goal=PC->GetControlRotation().Yaw;
        const double Now=FMath::FindDeltaAngleDegrees(Goal,Eye.Rotation.Yaw);
        const double Next=FMath::FindDeltaAngleDegrees(Goal,Intent.Predicted.Rotation.Yaw);
        UE_LOG(LogTemp,Display,TEXT("GAZE_TURN_VIEW ready=%d residual=%.4f forecast=%.4f fov=%.4f preview=%.4f"),
            int(State==EGazePhase::Ready),Now,Next,Eye.HorizontalFov,Intent.Predicted.HorizontalFov);
        if (Done) return State==EGazePhase::Ready && FMath::Abs(Now)<.01 && FMath::Abs(Next)<.01 &&
            Eye.HorizontalFov==36.f && FMath::IsNearlyEqual(Intent.Predicted.HorizontalFov,36.f,.01f);
        Camera.ProbePreview=Intent.Predicted;
        return State==EGazePhase::Accepted && FMath::Abs(Now)>.01 && Eye.HorizontalFov>36.f &&
            Now*Next>=-.001 && FMath::Abs(Next)<FMath::Abs(Now) &&
            Intent.Predicted.HorizontalFov<=Eye.HorizontalFov && Intent.Predicted.HorizontalFov>=35.99f;
    }
    if (Step==TEXT("acquire"))
    {
        FGazeRequest Bad = Spec;
        Bad.FocusCm = std::numeric_limits<float>::quiet_NaN();
        FGazeToken Foreign;
        return Camera.Request(Owner,Bad,Foreign)==EGazePhase::Rejected &&
            Camera.Request(Owner,Spec,Token)==EGazePhase::Accepted &&
            Camera.Request(Other,Spec,Foreign)==EGazePhase::Rejected &&
            !Camera.Release(Other,Token) && !Camera.Update(Owner,Token,Bad) &&
            Camera.Observe(Owner,Token,Eye)==EGazePhase::Accepted;
    }
    if (Step==TEXT("zoom"))
    {
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        if (!Camera.ReadFrusta(Intent,Views) || !Intent.bEquipment || Intent.EyeWeight!=1.f ||
            Views.Cut || Views.Frame!=GFrameCounter || !Views.Current.Frustum.Valid ||
            !Views.Predicted.Frustum.Valid ||
            Camera.Observe(Owner,Token,Eye)!=EGazePhase::Ready || Eye.HorizontalFov!=36.f ||
            !Camera.Update(Owner,Token,Spec) || Camera.Observe(Owner,Token,Eye)!=EGazePhase::Ready) return false;
        Spec.HorizontalFov = 22.f;
        const FVector Target = (Eye.Location+Eye.Rotation.Vector()*300.)*.01;
        const Unwritten::Perception::FBounds Subject{{Target.X,Target.Y,Target.Z},{.01,.01,.01},0.};
        return Views.Current.Frustum.Potential(Subject) && Views.Predicted.Frustum.Potential(Subject) &&
            Camera.Update(Owner,Token,Spec) && Camera.Observe(Owner,Token,Eye)==EGazePhase::Accepted &&
            !Camera.ReadFrusta(Intent,Views) && !Views.Current.Frustum.Valid && !Views.Predicted.Frustum.Valid;
    }
    if (Step==TEXT("renew"))
    {
        const auto Old = Token;
        return Camera.Observe(Owner,Old,Eye)==EGazePhase::Ready && Eye.HorizontalFov==22.f &&
            Camera.Release(Owner,Old) && Camera.Request(Owner,Spec,Token)==EGazePhase::Accepted &&
            Token.Generation!=Old.Generation && !Camera.Release(Owner,Old) && !Camera.Update(Owner,Old,Spec);
    }
    static TOptional<float> SceneTint;
    static bool HaveBaseline=false;
    if (Step==TEXT("exchange") || Step==TEXT("exchanging") || Step==TEXT("exchanged") ||
        Step==TEXT("offset"))
    {
        if (!HaveBaseline || Pawn.GetWorld()->GetNetMode()!=NM_Standalone) return false;
        static float PreviousTint=1.f;
        Spec.HorizontalFov = 22.f;
        Spec.EyeOffset = FVector(0.,12.,2.);
        Spec.Kelvin.Reset();
        Spec.ExposureEV = -.5f;
        if (Step==TEXT("exchange"))
        {
            PreviousTint=1.f;
            const FGazeToken Retired = Token;
            return Camera.Request(Other,Spec,Token)==EGazePhase::Accepted &&
                Token.Generation!=Retired.Generation && !Camera.Release(Owner,Retired) &&
                !Camera.Update(Owner,Retired,Spec) && Camera.Observe(Other,Token,Eye)==EGazePhase::Accepted;
        }
        auto* PC=Cast<APlayerController>(Pawn.GetController());
        if (!PC || !PC->PlayerCameraManager) return false;
        auto* Manager=PC->PlayerCameraManager.Get();
        const auto State=Camera.Observe(Other,Token,Eye);
        const TArray<FPostProcessSettings>* Layers=nullptr;
        const TArray<float>* Weights=nullptr;
        const TArray<EViewTargetBlendOrder>* Orders=nullptr;
        Manager->GetCachedPostProcessBlends(Layers,Weights,Orders);
        if (!Layers || !Weights || !Orders || Layers->Num()!=Weights->Num() || Layers->Num()!=Orders->Num()) return false;
        const auto& Main=Manager->GetCameraCacheView().PostProcessSettings;
        if (bool(Main.bOverride_WhiteTemp)!=SceneTint.IsSet() ||
            (SceneTint && Main.WhiteTemp!=*SceneTint)) return false;
        float OldTint=0.f;
        for (int32 I=0; I<Layers->Num(); ++I)
        {
            const auto& Post=(*Layers)[I];
            if ((*Orders)[I]==VTBlendOrder_Override && Post.bOverride_WhiteTemp && Post.WhiteTemp==5600.f)
                OldTint+=(*Weights)[I];
        }
        FGazeIntent Live;
        FreeGaze::FViewPair Views;
        if (!Camera.ReadFrusta(Live,Views) || !Live.bEquipment || Live.bCut || Eye.bObstructed) return false;
        const double Error=FVector::Distance(Live.Predicted.Location,Live.Destination);
        const double Left=FVector::Distance(Eye.Location,Live.Destination);
        UE_LOG(LogTemp,Display,TEXT("GAZE_EXCHANGE fov=%.3f predicted=%.3f white=%.4f left=%.3f error=%.3f"),
            Eye.HorizontalFov,Live.Predicted.HorizontalFov,OldTint,Left,Error);
        if (Error>.1 || !FMath::IsNearlyEqual(Live.Predicted.HorizontalFov,22.f,.01f)) return false;
        if (Step==TEXT("exchanging"))
        {
            if (!(OldTint>0.f && OldTint<PreviousTint)) return false;
            PreviousTint=OldTint;
            return State==EGazePhase::Accepted && Eye.HorizontalFov>22.f && Eye.HorizontalFov<45.f && Left>.01;
        }
        if (State!=EGazePhase::Ready || OldTint!=0.f || Left>=.1 || Eye.HorizontalFov!=22.f) return false;
        if (Step==TEXT("exchanged"))
        {
            Spec.EyeOffset.Y=0.;
            return Camera.Update(Other,Token,Spec) && Camera.Observe(Other,Token,Eye)==EGazePhase::Accepted &&
                !Camera.ReadFrusta(Live,Views);
        }
        return Camera.Release(Other,Token) && Camera.Observe(Other,Token,Eye)==EGazePhase::Rejected;
    }
    if (Step==TEXT("wall") || Step==TEXT("clear") || Step==TEXT("shelf") || Step==TEXT("roof") ||
        Step==TEXT("seal"))
    {
        // A camera-only blocker for one jump in a disposable solo world.
        // It cannot change the capsule trajectory, pose, world assets or saved map.
        UWorld* World = Pawn.GetWorld();
        if (World->GetNetMode()!=NM_Standalone || !FParse::Param(FCommandLine::Get(),TEXT("GazeBarrier")))
            return false;
        static TWeakObjectPtr<AActor> Wall;
        if (Step==TEXT("clear"))
            return Wall.IsValid() && Wall->GetWorld()==World && Wall->Destroy();
        if (Wall.IsValid() || Owner->GetScaledCapsuleRadius()>=45.f) return false;
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        AActor* Block = World->SpawnActor<AActor>(Params);
        if (!Block) return false;
        Wall = Block;
        const FRotator Facing(0.,Pawn.GetActorRotation().Yaw,0.);
        auto* Box = NewObject<UBoxComponent>(Block,NAME_None,RF_Transient);
        Block->SetRootComponent(Box);
        const bool Shelf = Step==TEXT("shelf"), Roof = Step==TEXT("roof"), Seal = Step==TEXT("seal");
        if (Seal && Camera.Observe(Owner,Token,Eye)==EGazePhase::Rejected)
        {
            Block->Destroy();
            return false;
        }
        const FVector Delta = Shelf ? FVector(0.,0.,12.) : Roof ? FVector(0.,0.,86.) : Facing.Vector()*50.;
        Box->InitBoxExtent(Seal ? FVector(900.) : Shelf ? FVector(160.,160.,42.) :
            Roof ? FVector(160.,160.,20.) : FVector(5.,200.,300.));
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
        Box->SetWorldLocationAndRotation(Pawn.GetActorLocation()+Delta,Facing);
        Box->RegisterComponent();
        return Box->IsRegistered();
    }
    if (Step==TEXT("enclosed") || Step==TEXT("recovered"))
    {
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        if (!PC || !PC->PlayerCameraManager || Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("GazeBarrier"))) return false;
        const auto& View = PC->PlayerCameraManager->GetCameraCacheView();
        if (Camera.Observe(Owner,Token,Eye)!=EGazePhase::Rejected ||
            Camera.Update(Owner,Token,Spec) || Camera.Release(Owner,Token)) return false;
        const bool Suppressed = View.PostProcessBlendWeight==1.f && View.PostProcessSettings.bOverride_SceneColorTint &&
            View.PostProcessSettings.SceneColorTint==FLinearColor::Black;
        FGazeIntent Live;
        FSceneViewProjectionData Projection;
        if (Step==TEXT("recovered"))
            return !Suppressed && Camera.ReadIntent(Live,Projection) && !Live.bEquipment;
        FGazeToken Blocked;
        return Suppressed && !Camera.ReadIntent(Live,Projection) &&
            Camera.Request(Owner,Spec,Blocked)==EGazePhase::Rejected;
    }
    if (Step==TEXT("raiseForecast") || Step==TEXT("lowerForecast"))
    {
        const bool Up = Step==TEXT("raiseForecast");
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        if (!Camera.ReadFrusta(Intent,Views) || Intent.bCut || Views.Cut ||
            Intent.Current.bObstructed || Intent.bEquipment!=Up || Intent.bTowardEye!=Up ||
            !Views.Current.Frustum.Valid || !Views.Predicted.Frustum.Valid) return false;
        const double Distance = FVector::Distance(Intent.Current.Location,Intent.Destination);
        const double Error = FVector::Distance(Intent.Predicted.Location,Intent.Destination);
        UE_LOG(LogTemp,Display,TEXT("GAZE_FORECAST raising=%d remaining=%.3f expectedError=%.3f fov=%.3f"),
            int(Up),Distance,Error,Intent.Predicted.HorizontalFov);
        return Distance>3. && Error<1. && FMath::IsNearlyEqual(Intent.Predicted.HorizontalFov,Up ? 36.f : 90.f,.1f);
    }
    if (Step==TEXT("grade") || Step==TEXT("gradeFirst") || Step==TEXT("gradeEnd") ||
        Step==TEXT("gradeStart") || Step==TEXT("gradeFull"))
    {
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        if (!PC || !PC->PlayerCameraManager || Pawn.GetWorld()->GetNetMode()!=NM_Standalone) return false;
        auto* Manager = PC->PlayerCameraManager.Get();
        const auto& Base = Manager->GetCameraCacheView();
        const TArray<FPostProcessSettings>* Layers = nullptr;
        const TArray<float>* Weights = nullptr;
        const TArray<EViewTargetBlendOrder>* Orders = nullptr;
        Manager->GetCachedPostProcessBlends(Layers,Weights,Orders);
        if (!Layers || !Weights || !Orders || Layers->Num()!=Weights->Num() ||
            Layers->Num()!=Orders->Num()) return false;
        const float Phase = (90.f-Base.FOV)/54.f;
        // Only this fixed single-player route uses the test signature.
        const auto& Scene = Base.PostProcessSettings;
        const auto Flags = [](const FPostProcessSettings& Settings) -> uint32
        {
            return (Settings.bOverride_WhiteTemp ? 1u : 0u) |
                (Settings.bOverride_DepthOfFieldFocalDistance ? 2u : 0u) |
                (Settings.bOverride_DepthOfFieldFstop ? 4u : 0u) |
                (Settings.bOverride_DepthOfFieldSensorWidth ? 8u : 0u) |
                (Settings.bOverride_DepthOfFieldMinFstop ? 16u : 0u);
        };
        static uint32 Baseline = MAX_uint32;
        if (Step==TEXT("gradeStart"))
        {
            Baseline = Flags(Scene);
            SceneTint.Reset();
            if (Scene.bOverride_WhiteTemp) SceneTint=Scene.WhiteTemp;
            HaveBaseline=true;
        }
        if (Baseline==MAX_uint32) return false;
        int32 Count = 0;
        for (int32 I=0; I<Layers->Num(); ++I)
        {
            const auto& Post = (*Layers)[I];
            if ((*Orders)[I]!=VTBlendOrder_Override ||
                (!Flags(Post) && !Post.bOverride_AutoExposureBias)) continue;
            if (Flags(Post)!=31 || !Post.bOverride_AutoExposureBias) return false;
            const float Weight = (*Weights)[I];
            const float EV = Post.AutoExposureBias-Base.PostProcessSettings.AutoExposureBias;
            UE_LOG(LogTemp,Display,TEXT("GAZE_GRADE phase=%.4f weight=%.4f ev=%.3f"),Phase,Weight,EV);
            if (!FMath::IsNearlyEqual(Phase,Weight,.001f) || !FMath::IsNearlyEqual(EV,1.f,.001f) ||
                Post.WhiteTemp!=5600.f ||
                Post.DepthOfFieldFocalDistance!=270.f || Post.DepthOfFieldFstop!=4.f ||
                Post.DepthOfFieldSensorWidth!=36.f) return false;
            ++Count;
        }
        if (Step==TEXT("gradeFull"))
            return Count==0 && Phase>=.999f && Flags(Scene)==31 && Scene.WhiteTemp==5600.f &&
                Scene.DepthOfFieldFocalDistance==270.f && Scene.bOverride_AutoExposureBias;
        // Exposure is relative to the live daylight grade. Its value may
        // change during the walk, so never restore a snapshot of that value.
        if (Flags(Scene)!=Baseline || (SceneTint && Scene.WhiteTemp!=*SceneTint)) return false;
        if (Step==TEXT("gradeStart") || Step==TEXT("gradeEnd"))
            return Count==0 && FMath::IsNearlyZero(Phase,.001f);
        if (Step==TEXT("gradeFirst")) return Count==1 && Phase>.98f && Phase<1.f;
        return Count==1 && Phase>=.40f && Phase<=.60f;
    }
    if (Step==TEXT("hitch"))
    {
        auto* PC = Cast<APlayerController>(Pawn.GetController());
        if (!PC || !PC->PlayerCameraManager || Pawn.GetWorld()->GetNetMode()!=NM_Standalone ||
            Camera.Observe(Owner,Token,Eye)!=EGazePhase::Ready || Eye.HorizontalFov!=36.f) return false;
        // Exercise the live coordinator without blocking a thread or advancing world time.
        FMinimalViewInfo Scratch = PC->PlayerCameraManager->GetCameraCacheView();
        const FGazeView Before = Eye;
        Scratch.FOV = 81.f;
        Camera.ModifyCamera(.75f,Scratch);
        FGazeIntent Intent;
        FreeGaze::FViewPair Views;
        return Camera.Observe(Owner,Token,Eye)==EGazePhase::Ready && Eye.HorizontalFov==36.f &&
            Scratch.FOV==36.f && !Eye.bObstructed && Eye.Location.Equals(Before.Location,.1) &&
            Eye.Rotation.Equals(Before.Rotation,.01) && Camera.ReadFrusta(Intent,Views) &&
            Intent.bEquipment && Intent.bCut && Views.Cut && Views.Frame==GFrameCounter &&
            Views.Current.Frustum.Valid && Views.Predicted.Frustum.Valid &&
            Views.Current.MetresToClip==Views.Predicted.MetresToClip && Camera.Update(Owner,Token,Spec);
    }
    if (Step==TEXT("release"))
        return Camera.Release(Owner,Token) && Camera.Observe(Owner,Token,Eye)==EGazePhase::Rejected;
    if (Step==TEXT("cut"))
    {
        Camera.Discontinuity();
        return !Camera.Release(Owner,Token) && Camera.Observe(Owner,Token,Eye)==EGazePhase::Rejected;
    }
    return false;
}

static void Run(const TArray<FString>& Args, UWorld* World)
{
    if (!World || World->WorldType!=EWorldType::PIE || (World->GetNetMode()!=NM_Standalone && !FParse::Param(FCommandLine::Get(),TEXT("GazePair"))) ||
        Args.Num()!=1 || !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("GazeProbe"))) return;
    auto* PC = World->GetFirstPlayerController();
    auto* Camera = UFreeGazeCamera::Find(PC);
    const bool Good = Camera && PC->GetCharacter() && Check(*Camera,*PC->GetCharacter(),Args[0]);
    UE_LOG(LogTemp,Display,TEXT("GAZE_PROBE %s %s"),*Args[0],Good ? TEXT("PASS") : TEXT("FAIL"));
}

static FAutoConsoleCommandWithWorldAndArgs Command(TEXT("FreeGaze.Check"),TEXT("Isolated PIE view contract"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
}
#endif
