#include "Horizon.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "HighResScreenshot.h"
#include "HAL/FileManager.h"
#include "PhotoIndex.h"

void AHorizonController::ToggleCleanView()
{
    if (!IsLocalController()) return;
    if (auto* Overlay=Cast<AWaymarkHUD>(GetHUD()))
    {
        Overlay->CleanView=!Overlay->CleanView;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_PHOTO clean=%d"),Overlay->CleanView);
    }
}

void AHorizonController::Photograph()
{
    RequestPhotograph(false);
}

void AHorizonController::RequestPhotograph(bool bFieldCamera)
{
    if (!IsLocalController() || !PlayerCameraManager || FScreenshotRequest::IsScreenshotRequested()) return;
    if (auto* Overlay=Cast<AWaymarkHUD>(GetHUD())) Overlay->CaptureFrame=GFrameCounter;
    const FMinimalViewInfo& Frame=PlayerCameraManager->GetCameraCacheView();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_PHOTO position=%s rotation=%s fov=%.2f"),
        *Frame.Location.ToString(),*Frame.Rotation.ToString(),Frame.FOV);
    if (!bFieldCamera)
    {
        FScreenshotRequest::RequestScreenshot(false,true);
        return;
    }
    if (GIsDumpingMovie || GIsHighResScreenshot) return;
    static const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("FieldLatency"));
    static const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("FieldSequential"));
    const double Start=Trace ? FPlatformTime::Seconds() : 0.;
    const bool Indexed=!Legacy && !GetHighResScreenshotConfig().bDateTimeBasedNaming;
    if (Indexed)
    {
        // Shared on the game thread just like the engine screenshot request.
        // Use the exact directory the verifier and Wayfinder album read.
        const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
        static FString LastFolder;
        static int32 Hint=0;
        if (Folder!=LastFolder) { Hint=0; LastFolder=Folder; }
        const auto Name=[&](int32 N){ return Folder / FString::Printf(TEXT("ScreenShot%05d.png"),N); };
        auto& Files=IFileManager::Get();
        const int32 Index=Unwritten::Photo::Next(Hint,[&](int32 N){ return Files.FileExists(*Name(N)); });
        if (Index<0) return;
        const FString File=Name(Index);
        if (Files.FileExists(*File)) return;
        FScreenshotRequest::RequestScreenshot(File,false,false,false,FIntRect(),true);
        Hint=Index+1;
    }
    else FScreenshotRequest::RequestScreenshot(false,true);
    if (Trace)
        UE_LOG(LogTemp,Display,TEXT("FIELD_FILENAME indexed=%d ms=%.3f"),
            int(Indexed),(FPlatformTime::Seconds()-Start)*1000.);
}

void AHorizonController::NextReferenceView()
{
    SetReferenceView(false);
}

void AHorizonController::ToggleCrosswind()
{
    SetReferenceView(true);
}

void AHorizonController::SetReferenceView(bool Crosswind)
{
    if (!IsLocalController() || !GetPawn()) return;
    TActorIterator<AIsland> Island(GetWorld());
    if (!Island || !Island->IsShowcase()) return;
    // The front door still uses the original seaward framing.
    const bool Windward=Island->Recipe.Version>=5 && !Island->WindwardViews.IsEmpty();
    const auto& Views=Windward ? Island->WindwardViews : Island->ReferenceViews;
    const bool WasWalking=ReferenceIndex==INDEX_NONE;
    const int32 Next=Crosswind ? Views.Num() : ReferenceIndex+1;
    if (Crosswind ? ReferenceIndex==Next : !Views.IsValidIndex(Next))
    {
        if (WasWalking) return;
        ReferenceIndex=INDEX_NONE;
        SetViewTarget(GetPawn());
        SetIgnoreMoveInput(false);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_REFERENCE walking"));
        return;
    }
    if (!ReferenceCamera.IsValid())
    {
        FActorSpawnParameters Options;
        Options.ObjectFlags|=RF_Transient;
        ReferenceCamera=GetWorld()->SpawnActor<ACameraActor>(Options);
        if (!ReferenceCamera.IsValid()) return;
    }
    auto* Rig=ReferenceCamera.Get();
    ReferenceIndex=Next;
    const auto& Cross=Windward ? Island->WindwardCrosswind : Island->CrosswindView;
    const auto& V=Crosswind ? Cross : Views[ReferenceIndex];
    Rig->SetActorLocationAndRotation(Island->GetActorLocation()+V.Location,V.Rotation);
    Rig->GetCameraComponent()->SetConstraintAspectRatio(false);
    Rig->GetCameraComponent()->SetFieldOfView(FMath::Clamp(V.FieldOfView,20.f,110.f));
    if (WasWalking) SetIgnoreMoveInput(true);
    SetViewTarget(Rig);
    UE_LOG(LogTemp,Display,TEXT("GENESIS_REFERENCE index=%d name=%s"),ReferenceIndex,*V.Label.ToString());
}
