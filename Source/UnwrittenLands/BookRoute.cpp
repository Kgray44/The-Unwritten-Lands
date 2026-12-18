// The CSV controller injector cannot navigate a Slate-only menu. Exercise
// its existing focus path in a private offscreen Development process.
#include "CoreMinimal.h"
#if UE_BUILD_DEVELOPMENT
#include "UI/WayfinderHUD.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
void ReviewOpenBook(const TArray<FString>& Args,UWorld* World)
{
    const TCHAR* Cmd=FCommandLine::Get();
    if (!World || World->WorldType!=EWorldType::Game || World->GetNetMode()!=NM_Standalone ||
        Args.Num()!=1 || !FParse::Param(Cmd,TEXT("BookRoute")) ||
        !FParse::Param(Cmd,TEXT("WaymarkTest")) || !FParse::Param(Cmd,TEXT("SaveToUserDir")) ||
        !FParse::Param(Cmd,TEXT("RenderOffscreen")) || !FParse::Param(Cmd,TEXT("unattended")) ||
        !FSlateApplication::IsInitialized()) return;
    const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
    FString Dir;
    if (Root.IsEmpty() || !FParse::Value(Cmd,TEXT("UserDir="),Dir) ||
        !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) ||
        !FPaths::GetCleanFilename(Dir).StartsWith(TEXT("BookRoute-")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir)) return;
    const auto* PC=World->GetFirstPlayerController();
    const auto* HUD=PC && PC->IsLocalController() ? Cast<AWayfinderHUD>(PC->GetHUD()) : nullptr;
    if (!HUD || !HUD->IsFieldMenuOpen()) return;
    if (Args[0]==TEXT("Frame"))
    {
        FScreenshotRequest::RequestScreenshot(true);
        return;
    }
    for (const FKey& Key : {EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,EKeys::Enter,EKeys::Escape})
    {
        if (Args[0]!=Key.ToString()) continue;
        const FKeyEvent Event(Key,FModifierKeysState(),0,false,0,0);
        auto& Slate=FSlateApplication::Get();
        const bool Handled=Slate.ProcessKeyDownEvent(Event);
        Slate.ProcessKeyUpEvent(Event);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_BOOK key=%s handled=%d"),*Args[0],int32(Handled));
        return;
    }
}
FAutoConsoleCommandWithWorldAndArgs BookRouteCommand(
    TEXT("Genesis.BookRoute"),TEXT("Private offscreen book verification"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReviewOpenBook),ECVF_Cheat);
}
#endif
