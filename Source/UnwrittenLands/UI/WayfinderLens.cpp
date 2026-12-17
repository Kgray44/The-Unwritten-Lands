#include "WayfinderLens.h"
#include "WayfinderPreferences.h"
#include "../Horizon.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

void UWayfinderLens::ResetOptics()
{
    Angle = 0;
    FocusMetres = 0;
    Iris = 4.f;
    Compensation = 0.f;
}

bool UWayfinderLens::ModifyCamera(float, FMinimalViewInfo& View)
{
    if (!Profile.IsValid() || !CameraOwner || !CameraOwner->GetOwningPlayerController()) return false;
    const auto* PC = CameraOwner->GetOwningPlayerController();
    const auto& Options = Profile->Options;
    if (!Coast.IsValid())
        for (TActorIterator<AIsland> It(PC->GetWorld()); It; ++It) { Coast = *It; break; }
    const float Sun = Coast.IsValid() ? Coast->DaylightWeight() : 0.f;
    auto& Grade = View.PostProcessSettings;
    if (Sun > 0.f)
    {
        View.PostProcessBlendWeight = 1.f;
        Grade.bOverride_AutoExposureBias = true;
        Grade.AutoExposureBias += Sun * Options.DaylightTenths * .1f;
        Grade.bOverride_LocalExposureHighlightContrastScale = true;
        Grade.LocalExposureHighlightContrastScale = FMath::Lerp(Grade.LocalExposureHighlightContrastScale,.72f,Sun);
        Grade.bOverride_LocalExposureShadowContrastScale = true;
        // Match the night meter at handoff so the canopy never snaps darker.
        Grade.LocalExposureShadowContrastScale = FMath::Lerp(.67f,.73f,Sun);
        Grade.bOverride_BloomIntensity = true;
        Grade.BloomIntensity = FMath::Lerp(Grade.BloomIntensity,.21f,Sun);
    }
    // Only change the transient view. The shared spring arm, camera component,
    // reference views and Core's inspection target retain their own values.
    if (PC->GetViewTarget() == PC->GetPawn() && PC->GetPawn())
    {
        if (Options.FieldOfView)
            View.FOV = FMath::Clamp(View.FOV * (Options.FieldOfView / 90.f), 20.f, 120.f);
        if (Options.Blur >= 0)
        {
            View.PostProcessSettings.bOverride_MotionBlurAmount = true;
            View.PostProcessSettings.MotionBlurAmount = Options.Blur * .01f;
        }
    }
    if (!Photographing) return false;
    View.PostProcessBlendWeight = 1.f;
    if (Angle) View.FOV = Angle;
    auto& Post = View.PostProcessSettings;
    if (FocusMetres)
    {
        Post.bOverride_DepthOfFieldFocalDistance = true;
        Post.DepthOfFieldFocalDistance = FocusMetres * 100.f;
        Post.bOverride_DepthOfFieldFstop = true;
        Post.DepthOfFieldFstop = Iris;
    }
    if (Compensation != 0.f)
    {
        Post.bOverride_AutoExposureBias = true;
        Post.AutoExposureBias += Compensation;
    }
    return false;
}
