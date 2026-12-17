#include "WayfinderLens.h"
#include "WayfinderPreferences.h"
#include "../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

void UWayfinderLens::ResetOptics()
{
    Pan = Tilt = 0.f;
    Angle = 0;
    FocusMetres = 0;
    Iris = 4.f;
    Compensation = 0.f;
}

bool UWayfinderLens::ProcessViewRotation(AActor* Target, float, FRotator&, FRotator& Delta)
{
    const auto* PC = CameraOwner ? CameraOwner->GetOwningPlayerController() : nullptr;
    if (!Profile.IsValid() || !PC || !Target || Target != PC->GetPawn() || Photographing) return false;
    const auto& O = Profile->Options;
    if (O.Mouse==100 && O.Stick==100 && !O.DeadZone && !O.InvertMouse && !O.InvertStick) return false;
    float MX, MY, X, Y;
    PC->GetInputMouseDelta(MX, MY);
    PC->GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, X, Y);
    const float Radius = FMath::Sqrt(X*X+Y*Y);
    // Enhanced Input has already combined the devices. Give an active
    // mouse priority when someone is using both in the same frame.
    if (!FMath::IsNearlyZero(MX) || !FMath::IsNearlyZero(MY))
    {
        Delta.Yaw *= O.Mouse*.01;
        Delta.Pitch *= O.Mouse*(O.InvertMouse ? -.01 : .01);
    }
    else if (Radius > 0.f)
    {
        const double Gain = Radius <= O.DeadZone*.01f ? 0. : O.Stick*.01;
        Delta.Yaw *= Gain;
        Delta.Pitch *= O.InvertStick ? -Gain : Gain;
    }
    return false;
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
    // One rendered scene, with a transient POV override only during the
    // first solo visit to the menu. Never move the walker or set view target.
    if (auto* Scene = OpeningIsland.Get(); Scene && Scene->Ready && !Scene->ReferenceViews.IsEmpty())
    {
        const auto& CoastView = Scene->ReferenceViews[0];
        const FVector Spot = Scene->GetActorLocation() + CoastView.Location;
        double Floor = 0.;
        if (Scene->FloorAt(Spot,Floor) && Floor <= 0. && CoastView.Location.Z > 100. &&
            !CoastView.Rotation.ContainsNaN() && FMath::IsFinite(CoastView.FieldOfView))
        {
            View.Location = Spot;
            View.Rotation = CoastView.Rotation;
            View.FOV = FMath::Clamp(CoastView.FieldOfView,20.f,110.f);
        }
    }
    if (!Photographing) return false;
    View.Rotation.Yaw += Pan;
    View.Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Rotation.Pitch)+Tilt,-89.,89.);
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
