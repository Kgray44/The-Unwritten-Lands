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
    if (!IsLocalController() || !GetPawn()) return;
    TActorIterator<AIsland> Island(GetWorld());
    if (!Island || !Island->IsShowcase()) return;
    const auto& Views=Island->ReferenceViews;
    if (Views.IsEmpty()) return;
    if (!Views.IsValidIndex(++ReferenceIndex))
    {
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
        if (!ReferenceCamera.IsValid()) { ReferenceIndex=INDEX_NONE; return; }
    }
    auto* Rig=ReferenceCamera.Get();
    const auto& V=Views[ReferenceIndex];
    Rig->SetActorLocationAndRotation(Island->GetActorLocation()+V.Location,V.Rotation);
    Rig->GetCameraComponent()->SetConstraintAspectRatio(false);
    Rig->GetCameraComponent()->SetFieldOfView(FMath::Clamp(V.FieldOfView,20.f,110.f));
    if (!ReferenceIndex) SetIgnoreMoveInput(true);
    SetViewTarget(Rig);
    UE_LOG(LogTemp,Display,TEXT("GENESIS_REFERENCE index=%d name=%s"),ReferenceIndex,*V.Label.ToString());
}
