#include "FieldAccess.h"
#include "FieldCamera.h"
#include "../Horizon.h"
#include "../UI/WayfinderHUD.h"
#include "../Camera/FreeGazeCamera.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"

FFieldAccess FFieldAccess::Read(AHorizonController& PC)
{
    FFieldAccess Out;
    if (!IsInGameThread() || !PC.IsLocalController() || !PC.GetLocalPlayer()) return Out;
    const auto* HUD=Cast<AWayfinderHUD>(PC.GetHUD());
    auto* Body=PC.GetCharacter();
    if (!HUD || !IsValid(Body) || PC.GetPawn()!=Body || Body->GetController()!=&PC || !PC.GetWorld()) return Out;

    // Quick O is independent of the equipment component. Include the release
    // sample so opening a wheel cannot turn a held shutter into confirmation.
    Out.Local=true;
    Out.InspectReserved=PC.GrappleInHand();
    Out.CaptureFrame=HUD->CaptureFrame==GFrameCounter || FScreenshotRequest::IsScreenshotRequested() ||
        GIsHighResScreenshot || GIsDumpingMovie;
    Out.HideHUD=HUD->CleanView || Out.CaptureFrame;
    const auto InUse=[&PC](FKey Key)
    {
        return PC.IsInputKeyDown(Key) || PC.WasInputKeyJustPressed(Key) || PC.WasInputKeyJustReleased(Key);
    };
    Out.CommandDown=InUse(EKeys::O) || InUse(EKeys::RightMouseButton);
    auto* Kit=Body->FindComponentByClass<UFieldCamera>();
    if (!IsValid(Kit) || !Kit->IsRegistered()) return Out;
    Out.Installed=true;
    if (!Kit->IsComponentTickEnabled() || Kit->Driver.Get()!=&PC || !Kit->Definition)
    {
        Out.InspectReserved=true;
        return Out;
    }
    Out.Phase=Kit->Action.State;
    Out.InspectReserved|=Kit->ConsumesInspect();
    Out.Finder=Kit->Looking();
    Out.Reviewing=Kit->ReviewWanted;
    Out.PreviewReady=Kit->HasFieldPreview();
    Out.Saving=Kit->PendingId!=0 || Kit->Verifying;
    Out.HideHUD=Out.HideHUD || Out.Finder;
    const auto* D=Kit->Definition.Get();
    Out.CommandDown=Out.CommandDown || InUse(Kit->CoreBindings ? EKeys::B : D->Equip) ||
        InUse(Kit->CoreBindings ? EKeys::LeftMouseButton : D->Shutter) ||
        InUse(EKeys::Gamepad_DPad_Up) || InUse(EKeys::Gamepad_LeftTrigger) || InUse(EKeys::Gamepad_RightTrigger);
    const auto* Move=Body->GetCharacterMovement();
    Out.InputAllowed=PC.GetViewTarget()==Body && PC.PlayerCameraManager && !HUD->IsFieldMenuOpen() &&
        !PC.IsPaused() && !PC.bShowMouseCursor && !Kit->WindowGate.AwaitNeutral && Kit->HasFieldWindow() &&
        (D->bAllowAirborne || (Move && !Move->IsFalling())) && !Kit->HandsOccupied();
    if (!Out.Finder || !Out.InputAllowed) return Out;
    Out.Minimal=Kit->Display==2;
    const auto* Game=PC.GetGameInstance();
    if (!Game || Game->GetLocalPlayers().Num()!=1) return Out;
    Out.HideFinder=Out.CaptureFrame || Out.Minimal || HUD->GuideOpen ||
        (HUD->CleanView && Kit->Suppressed.Get()!=HUD);
    if (Out.Reviewing) return Out;
    Out.Manual=Kit->ManualFocus;
    Out.FocusLocked=Kit->FocusHold.IsValid();
    Out.Settings=Kit->Lens;

    // Observe accepts a one-frame-old view during tick. Only report readings
    // after the actual camera update of this frame, never during a blend.
    if (!Kit->Applied) return Out;
    if (Kit->GazeId)
    {
        auto* Camera=Cast<UFreeGazeCamera>(Kit->Coordinator.Get());
        FGazeView View;
        if (!Camera || Camera->Observe(Kit,{Camera,Kit->GazeId},View)!=EGazePhase::Ready ||
            View.Frame!=GFrameCounter || View.bObstructed) return Out;
    }
    else if (!Kit->Trial.IsValid() || Kit->OpticalFrame!=GFrameCounter) return Out;
    const auto& Cache=PC.PlayerCameraManager->GetCameraCacheView();
    const auto& Post=Cache.PostProcessSettings;
    if (!Post.bOverride_DepthOfFieldFocalDistance || !Post.bOverride_DepthOfFieldFstop) return Out;
    Out.HorizontalDegrees=Cache.FOV;
    Out.AppliedFocusCm=Post.DepthOfFieldFocalDistance;
    Out.AppliedFStop=Post.DepthOfFieldFstop;
    const auto* Client=PC.GetWorld()->GetGameViewport();
    if (!Client || !Client->Viewport || Client->Viewport->GetSceneHDREnabled()) return Out;
    const auto Size=Client->Viewport->GetRenderTargetTextureSizeXY();
    Out.ShutterIdle=Size.X>0 && Size.Y>0 && Size.X<=8192 && Size.Y<=8192 &&
        int64(Size.X)*Size.Y<=9*1024*1024 && FPlatformTime::Seconds()-Kit->LastRequest>=.45;
    return Out;
}
