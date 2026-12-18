// One physical edge through the real controller mapping. Enhanced Input's
// Input.-key flushes other held keys, which changes modifier chords.
#if WITH_EDITOR
#include "../FieldCamera.h"
#if __has_include("../../Landscape/LivingLandscape.h")
#include "../../Landscape/LivingLandscape.h"
#endif
#include "../../Horizon.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#if __has_include("../../Wildlife/LivingWilds.h")
#include "../../Wildlife/LivingWilds.h"
#include "Camera/PlayerCameraManager.h"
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
        EKeys::W,EKeys::V,EKeys::C,EKeys::F,EKeys::I,EKeys::M,EKeys::P,EKeys::O,EKeys::Z,EKeys::X,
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
