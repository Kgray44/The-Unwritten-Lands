#pragma once

#include "CoreMinimal.h"
#include "Engine/Scene.h"

namespace Radiance
{
// Optional SDR walking view, after Wayfinder's daylight blend. The caller
// verifies the actual bilateral profile and excludes optics and modal views.
// Each call must receive this view's fresh transient post-process settings.
inline bool ShapeDaylight(FPostProcessSettings& Grade,float Day,float Amount=0.f)
{
    if (!(Day>0.f && Day<=1.f && Amount>0.f && Amount<=1.f) ||
        Grade.LocalExposureMethod!=ELocalExposureMethod::Bilateral ||
        !Grade.bOverride_LocalExposureHighlightContrastScale ||
        Grade.LocalExposureHighlightContrastCurve ||
        Grade.bOverride_LocalExposureHighlightThreshold ||
        Grade.bOverride_LocalExposureHighlightThresholdStrength ||
        !FMath::IsNearlyZero(Grade.LocalExposureHighlightThreshold) ||
        !FMath::IsNearlyEqual(Grade.LocalExposureHighlightThresholdStrength,1.f))
        return false;
    const float Weight=Day*Amount;
    const float Base=Grade.LocalExposureHighlightContrastScale;
    // Decline a different input curve instead of stepping across it at dawn.
    if (!FMath::IsNearlyEqual(Base,FMath::Lerp(1.f,.72f,Day),1.e-5f) || Base>=1.f)
        return false;
    Grade.LocalExposureHighlightContrastScale=Base-.06f*Weight;
    Grade.bOverride_LocalExposureHighlightThreshold=true;
    Grade.LocalExposureHighlightThreshold=.15f*Weight;
    Grade.bOverride_LocalExposureHighlightThresholdStrength=true;
    Grade.LocalExposureHighlightThresholdStrength=1.f-.25f*Weight;
    return true;
}
}
