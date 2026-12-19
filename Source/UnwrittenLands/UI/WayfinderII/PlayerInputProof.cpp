// Input only. Keep the production menu, availability checks and slate routing intact.
#if !UE_BUILD_SHIPPING
#include "CoreMinimal.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/World.h"
#include "UnrealClient.h"
#include "HAL/IConsoleManager.h"

namespace WayfinderPlayerProof
{
static void Send(const TArray<FString>& Args,UWorld* World)
{
    const auto* Cmd=FCommandLine::Get();
    FString Root;
    if (!World || World->GetNetMode()!=NM_Standalone || Args.IsEmpty() ||
        !FParse::Param(Cmd,TEXT("unattended")) || !FParse::Param(Cmd,TEXT("RenderOffscreen")) ||
        !FParse::Param(Cmd,TEXT("SaveToUserDir")) || !FParse::Value(Cmd,TEXT("UserDir="),Root) ||
        !FPaths::GetCleanFilename(Root).StartsWith(TEXT("PlayerProof-")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(Root)) ||
        FParse::Param(Cmd,TEXT("BookRoute")) || FParse::Param(Cmd,TEXT("IdentityReview")) ||
        FParse::Param(Cmd,TEXT("LegacyWardrobe")) || !FSlateApplication::IsInitialized()) return;
    auto& App=FSlateApplication::Get();
    const FString& Op=Args[0];
    const auto Focused=App.GetKeyboardFocusedWidget();
    UE_LOG(LogTemp,Display,TEXT("PLAYER_INPUT %s focus=%s"),*Op,Focused ? *Focused->GetTypeAsString() : TEXT("-"));
    if (Op==TEXT("Shot")) { FScreenshotRequest::RequestScreenshot(true); return; }
    if (Op==TEXT("Type") && Args.Num()==2)
    {
        for (TCHAR Ch:Args[1]) App.ProcessKeyCharEvent(FCharacterEvent(Ch,FModifierKeysState(),0,false));
        return;
    }
    if (Op==TEXT("Stick") && Args.Num()==2)
    {
        App.ProcessAnalogInputEvent(FAnalogInputEvent(EKeys::Gamepad_RightX,FModifierKeysState(),0,false,0,0,FCString::Atof(*Args[1])));
        return;
    }
    if (Args.Num()==3)
    {
        static FVector2D At(0.,0.);
        static TSet<FKey> Buttons;
        const FVector2D Prev=At;
        At=FVector2D(FCString::Atof(*Args[1]),FCString::Atof(*Args[2]));
        App.ProcessMouseMoveEvent(FPointerEvent(0,At,Prev,Buttons,EKeys::Invalid,0.f,FModifierKeysState()));
        if (Op==TEXT("Press"))
        {
            Buttons.Add(EKeys::LeftMouseButton);
            App.ProcessMouseButtonDownEvent(nullptr,FPointerEvent(0,At,At,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState()));
        }
        else if (Op==TEXT("Release"))
        {
            Buttons.Reset();
            App.ProcessMouseButtonUpEvent(FPointerEvent(0,At,At,Buttons,EKeys::LeftMouseButton,0.f,FModifierKeysState()));
        }
        else if (Op==TEXT("Zoom")) App.ProcessMouseWheelOrGestureEvent(
            FPointerEvent(0,At,At,Buttons,EKeys::MouseWheelAxis,1.f,FModifierKeysState()),nullptr);
        return;
    }
    const FKey Key{FName(*Op)};
    if (!Key.IsValid()) return;
    const FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
    App.ProcessKeyDownEvent(Event);
    App.ProcessKeyUpEvent(Event);
}
static FAutoConsoleCommandWithWorldAndArgs Command(TEXT("Genesis.PlayerInput"),TEXT("Private standalone input regression"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Send),ECVF_Cheat);
}
#endif
