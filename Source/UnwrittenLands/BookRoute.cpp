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
#if WITH_EDITOR
#include "Horizon.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#endif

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
    auto* PC=World->GetFirstPlayerController();
    const auto* HUD=PC && PC->IsLocalController() ? Cast<AWayfinderHUD>(PC->GetHUD()) : nullptr;
#if WITH_EDITOR
    const bool UplandLook=FParse::Param(Cmd,TEXT("UplandLook")) &&
        FParse::Param(Cmd,TEXT("VerdantGenesis")) && FParse::Param(Cmd,TEXT("ValleyUplands")) &&
        FParse::Param(Cmd,TEXT("ValleyPilot")) && FParse::Param(Cmd,TEXT("ValleyForest")) &&
        !FParse::Param(Cmd,TEXT("LoadWaymark"));
    // Hold the same viewing directions in the two isolated west walks.
    // The normal camera, movement inputs and collision still move the pawn.
    if (HUD && !HUD->IsFieldMenuOpen() && PC->GetCharacter() &&
        (UplandLook || (FParse::Param(Cmd,TEXT("CoveMenuReview")) &&
            (FParse::Param(Cmd,TEXT("CoveWest")) != FParse::Param(Cmd,TEXT("CoveWestControl"))))) &&
        !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD")).IsEmpty())
    {
        for (TActorIterator<AIsland> It(World);It;++It)
        {
            if (UplandLook ? (It->IsVerdantCove() || !It->ReadyValley() || It->Digest!=0x1d843395u)
                           : !It->IsVerdantCove()) continue;
            if (UplandLook && Args[0]==TEXT("Canopy")) PC->SetControlRotation(FRotator(5.,-135.,0.));
            else if (UplandLook && Args[0]==TEXT("ReturnUpland")) PC->SetControlRotation(FRotator(3.,45.,0.));
            else if (UplandLook && Args[0]==TEXT("Roots")) PC->SetControlRotation(FRotator(-12.,-135.,0.));
            else if (Args[0]==TEXT("West")) PC->SetControlRotation(FRotator(12.,180.,0.));
            else if (Args[0]==TEXT("Southwest")) PC->SetControlRotation(FRotator(3.,-130.,0.));
            else if (Args[0]==TEXT("Northeast")) PC->SetControlRotation(FRotator(3.,50.,0.));
            else if (Args[0]==TEXT("Observe"))
            {
                FVector Eye;
                FRotator View;
                PC->GetPlayerViewPoint(Eye,View);
                const auto Feet=It->GetActorTransform().InverseTransformPosition(PC->GetCharacter()->GetActorLocation());
                const auto Local=It->GetActorTransform().InverseTransformPosition(Eye);
                UE_LOG(LogTemp,Display,TEXT("COVE_WEST_VIEW pawn=%.3f,%.3f,%.3f eye=%.3f,%.3f,%.3f rot=%.4f,%.4f"),
                    Feet.X,Feet.Y,Feet.Z,Local.X,Local.Y,Local.Z,View.Pitch,View.Yaw);
            }
            return;
        }
    }
#endif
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
