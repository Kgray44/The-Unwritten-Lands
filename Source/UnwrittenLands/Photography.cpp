#include "Horizon.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UnrealClient.h"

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
    if (!IsLocalController() || !PlayerCameraManager || FScreenshotRequest::IsScreenshotRequested()) return;
    if (auto* Overlay=Cast<AWaymarkHUD>(GetHUD())) Overlay->CaptureFrame=GFrameCounter;
    const FMinimalViewInfo& Frame=PlayerCameraManager->GetCameraCacheView();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_PHOTO position=%s rotation=%s fov=%.2f"),
        *Frame.Location.ToString(),*Frame.Rotation.ToString(),Frame.FOV);
    FScreenshotRequest::RequestScreenshot(false,true);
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
