// One physical edge through the real controller mapping. Enhanced Input's
// Input.-key flushes other held keys, which changes modifier chords.
#if WITH_EDITOR
#include "../FieldCamera.h"
#if __has_include("../../Landscape/LivingLandscape.h")
#include "../../Landscape/LivingLandscape.h"
#endif
#include "../../Horizon.h"
#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/GameInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Character.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#if __has_include("../../Wildlife/LivingWilds.h")
#include "../../Wildlife/LivingWilds.h"
#endif

namespace FieldKeyTest
{
static TAutoConsoleVariable<int32> RegionSupport(TEXT("FieldCamera.Regions"),
    int32(FieldKit::SupportsPrintGate<AHorizonController,FIntRect>),
    TEXT("Private editor test for photographic regions"),ECVF_ReadOnly);
#if __has_include("../../Landscape/LivingLandscape.h")
static TAutoConsoleVariable<int32> BloomSupport(TEXT("FieldCamera.BloomSupport"),
    int32(FieldKit::HasBloomDepth<ULivingLandscape,FVector>),
    TEXT("Private editor test for the optional landscape depth query"),ECVF_ReadOnly);
#endif
// A global Shot issued between ticks can be consumed by a level editor
// viewport. Issue it immediately before the owning PIE viewport processes
// screenshots. These are motion diagnostics only, never Field prints.
static FDelegateHandle MotionHandle;
// A wrist can roll 180 degrees without moving either contact point.
// Sample the final mesh pose at the same viewport event, including release.
static void RecordGrip(const USkeletalMeshComponent* Body,int32 Index,const FString& Leaf)
{
    const auto& Pose=Body->GetComponentSpaceTransforms();
    FString Sample;
    for (const FName Name : {FName(TEXT("lowerarm_r")),FName(TEXT("hand_r")),
        FName(TEXT("lowerarm_l")),FName(TEXT("hand_l")),FName(TEXT("index_01_r")),
        FName(TEXT("index_02_r")),FName(TEXT("index_03_r")),FName(TEXT("thumb_01_r")),
        FName(TEXT("thumb_02_r")),FName(TEXT("thumb_03_r")),FName(TEXT("index_01_l")),
        FName(TEXT("index_02_l")),FName(TEXT("index_03_l"))})
    {
        const int32 Bone=Body->GetBoneIndex(Name);
        if (!Pose.IsValidIndex(Bone)) return;
        const auto Q=Pose[Bone].GetRotation();
        Sample.Appendf(TEXT(" %s=%.6f,%.6f,%.6f,%.6f"),*Name.ToString(),Q.X,Q.Y,Q.Z,Q.W);
    }
    UE_LOG(LogTemp,Display,TEXT("FIELD_JOINTS i=%d leaf=%s%s"),Index,*Leaf,*Sample);
}
static void CaptureMotion(AHorizonController* PC,int32 Index)
{
    auto& Event=UGameViewportClient::OnViewportRendered();
    Event.Remove(MotionHandle);
    MotionHandle=Event.AddWeakLambda(PC,[PC,Index](FViewport* Surface)
    {
        auto* Client=PC->GetWorld() ? PC->GetWorld()->GetGameViewport() : nullptr;
        if (!Client || !Surface || Client->Viewport!=Surface) return;
        UGameViewportClient::OnViewportRendered().Remove(MotionHandle);
        MotionHandle.Reset();
        auto* Walker=Cast<ACharacter>(PC->GetPawn());
        auto* Kit=Walker ? Walker->FindComponentByClass<UFieldCamera>() : nullptr;
        if (!Kit || !PC->PlayerCameraManager || !Walker->GetMesh() || PC->GetViewTarget()!=Walker ||
            FScreenshotRequest::IsScreenshotRequested() || GIsHighResScreenshot || GIsDumpingMovie ||
            Surface->GetSceneHDREnabled()) return;
        const FIntPoint Size=Surface->GetRenderTargetTextureSizeXY();
        if (Size.X<=0 || Size.Y<=0 || int64(Size.X)*Size.Y>1920*1080) return;
        const bool Visible=Kit->Prop && Kit->Prop->IsVisible();
        double ErrorCm=-1.,SupportCm=-1.,ButtonCm=-1.;
        FVector At=FVector::ZeroVector;
        if (Visible && Kit->Definition)
        {
            const auto& Model=Kit->Prop->GetComponentTransform();
            At=Kit->Prop->GetRelativeLocation();
            const FVector Grip=Model.TransformPosition(Kit->Definition->RightGrip);
            SupportCm=FVector::Dist(Model.TransformPosition(Kit->Definition->LeftGrip),
                Walker->GetMesh()->GetSocketLocation(TEXT("hand_l")));
            ButtonCm=FVector::Dist(Model.TransformPosition(Kit->Definition->ShutterCm),
                Walker->GetMesh()->GetSocketLocation(TEXT("index_03_r")));
            ErrorCm=FVector::Dist(Grip,Walker->GetMesh()->GetSocketLocation(TEXT("hand_r")));
        }
        FScreenshotRequest::RequestScreenshot(false,true);
        if (FScreenshotRequest::IsScreenshotRequested())
        {
            UE_LOG(LogTemp,Display,TEXT("FIELD_VIEWPORT i=%d leaf=%s phase=%d visible=%d wristCm=%.5f supportCm=%.5f buttonCm=%.5f at=%.5f,%.5f,%.5f first=%d fov=%.3f"),
                Index,*FPaths::GetBaseFilename(FScreenshotRequest::GetFilename()),Kit->CameraPhase(),int(Visible),
                ErrorCm,SupportCm,ButtonCm,At.X,At.Y,At.Z,int(PC->LocalWalkState().bFirstPerson),
                double(PC->PlayerCameraManager->GetFOVAngle()));
            if (!FParse::Param(FCommandLine::Get(),TEXT("FieldMinimal")))
                RecordGrip(Walker->GetMesh(),Index,FPaths::GetBaseFilename(FScreenshotRequest::GetFilename()));
        }
    });
}

static void Send(const TArray<FString>& Args,UWorld* World)
{
    if (!World || World->WorldType!=EWorldType::PIE || Args.Num()!=1 ||
        !FParse::Param(FCommandLine::Get(),TEXT("unattended")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("FieldCamera")) ||
        !FParse::Param(FCommandLine::Get(),TEXT("FieldEdges"))) return;
    auto* PC=Cast<AHorizonController>(UGameplayStatics::GetPlayerController(World,0));
    if (!PC || !PC->IsLocalController() || PC->GetWorld()!=World || !PC->GetPawn() ||
        !PC->GetPawn()->FindComponentByClass<UFieldCamera>()) return;
    const auto& Action=Args[0];
    const bool Down=Action.StartsWith(TEXT("+"));
    if (!Down && !Action.StartsWith(TEXT("-"))) return;
    const FString Name=Action.Mid(1);
    if (Down && Name.StartsWith(TEXT("MotionFrame")) && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("FieldMotion")) && World->GetGameInstance() &&
        World->GetGameInstance()->GetLocalPlayers().Num()==1)
    {
        const FString Number=Name.RightChop(11);
        const int32 Index=FCString::Atoi(*Number);
        if (Index>=0 && Index<144 && Number==FString::FromInt(Index)) CaptureMotion(PC,Index);
        return;
    }
    if (Down && Name==TEXT("CancelReview") && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("FieldStorage")))
    {
        PC->GetPawn()->FindComponentByClass<UFieldCamera>()->TestReviewCancellation();
        return;
    }
    if (Name==TEXT("DiskFull") && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("FieldStorage")))
    {
        PC->GetPawn()->FindComponentByClass<UFieldCamera>()->SimulateFullDisk(Down);
        return;
    }
    if (Name==TEXT("Background") && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("FieldFocusLoss")))
    {
        PC->GetPawn()->FindComponentByClass<UFieldCamera>()->SimulateBackground(Down);
        return;
    }
#if __has_include("../../Wildlife/LivingWilds.h")
    if (Down && Name==TEXT("Pan") && World->GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("FieldFlock")) &&
        FParse::Param(FCommandLine::Get(),TEXT("LivingWilds")))
    {
        // Keep the same subject for this standalone take, even at a
        // crossing. No focus injection, animal placement or simulation edit.
        static TWeakObjectPtr<UWorld> Take;
        static uint32 BirdId=0;
        auto* Wildlife=World->GetSubsystem<UWildlifeWorld>();
        if (!Wildlife || !PC->PlayerCameraManager) return;
        const FVector Eye=PC->PlayerCameraManager->GetCameraLocation();
        const bool Swimming=FParse::Param(FCommandLine::Get(),TEXT("FieldSwim"));
        const FName Kind(Swimming ? TEXT("Stream trout") : TEXT("Silver gull"));
        double Best=Swimming ? 750. : 22000.;
        uint32 Selected=0;
        FVector Aim=FVector::ZeroVector;
        for (const FWildSubject& Bird : Wildlife->Subjects())
        {
            if (Bird.Species!=Kind || (Take.Get()==World && Bird.Id!=BirdId)) continue;
            const FVector Vector=Bird.Center-Eye;
            const double Distance=Vector.Size();
            if (Distance>=Best || Distance<(Swimming ? 100. : 300.) || (!Swimming && Take.Get()!=World && Vector.X<=0.)) continue;
            if (World->LineTraceTestByChannel(Eye,Bird.Center,ECC_Visibility,
                FCollisionQueryParams(SCENE_QUERY_STAT(FieldPan),true,PC->GetPawn()))) continue;
            Best=Distance;
            Selected=Bird.Id;
            Aim=Vector;
        }
        if (!Aim.IsNearlyZero())
        {
            if (Take.Get()!=World)
            {
                Take=World;
                BirdId=Selected;
                UE_LOG(LogTemp,Display,TEXT("FIELD_PAN id=%u"),BirdId);
            }
            PC->SetControlRotation(Aim.Rotation());
        }
        return;
    }
#endif
    static const FKey Allowed[]={
        EKeys::W,EKeys::V,EKeys::B,EKeys::C,EKeys::F,EKeys::I,EKeys::M,EKeys::P,EKeys::O,EKeys::Z,EKeys::X,
        EKeys::Tab,EKeys::PageUp,EKeys::Gamepad_RightThumbstick,EKeys::BackSpace,EKeys::Home,EKeys::End,EKeys::Insert,EKeys::LeftControl,EKeys::RightShift,
        EKeys::MouseScrollUp,EKeys::MouseScrollDown,EKeys::LeftMouseButton,EKeys::RightMouseButton,
        EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Gamepad_DPad_Up,
        EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_FaceButton_Top,
        EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Right
    };
    for (const FKey& Key : Allowed)
    {
        if (Key.ToString()!=Name) continue;
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_INPUT %s shift=%d ctrl=%d"),*Action,
                   PC->IsInputKeyDown(EKeys::RightShift),PC->IsInputKeyDown(EKeys::LeftControl));
        return;
    }
    UE_LOG(LogTemp,Error,TEXT("FIELD_INPUT unsupported test key"));
}
static FAutoConsoleCommandWithWorldAndArgs Command(TEXT("FieldCamera.TestKey"),TEXT("Unattended PIE camera input"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Send));
}
#endif
