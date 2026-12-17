#include "WayfinderLens.h"
#include "WayfinderPreferences.h"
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
