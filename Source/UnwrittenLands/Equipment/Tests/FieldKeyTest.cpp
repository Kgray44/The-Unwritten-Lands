// One physical edge through the real controller mapping. Enhanced Input's
// Input.-key flushes other held keys, which changes modifier chords.
#if WITH_EDITOR
#include "../FieldCamera.h"
#include "../../Horizon.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"

namespace FieldKeyTest
{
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
    static const FKey Allowed[]={
        EKeys::W,EKeys::V,EKeys::C,EKeys::F,EKeys::I,EKeys::M,EKeys::P,EKeys::O,EKeys::Z,EKeys::X,
        EKeys::Tab,EKeys::PageUp,EKeys::Gamepad_RightThumbstick,EKeys::BackSpace,EKeys::Home,EKeys::End,EKeys::Insert,EKeys::LeftControl,EKeys::RightShift,
        EKeys::MouseScrollUp,EKeys::MouseScrollDown,EKeys::LeftMouseButton,EKeys::RightMouseButton,
        EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Gamepad_DPad_Up,
        EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,
        EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Right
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
