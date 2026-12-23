#pragma once
#include "ForestEye.h"
#include <algorithm>

// The visual twin may use a different measured reflectance/contrast range.
// Adapt only its walking eye, not illumination, sky, sunlight or fog.
namespace Radiance::LanternExposure
{
struct FAdjustment { float Exposure=0, ShadowContrastDelta=0; };
inline FAdjustment Resolve(const ForestEye::FInput& I,const ForestEye::FResponse& R,float Ceiling)
{
    if (!I.Current || I.Light<=0.f || Ceiling<=0.f || I.Day<=0.f)
        return {};
    for (float V : {I.Light,Ceiling,I.Day,I.Sunward,I.Open,I.Centre,I.Lit,I.Dark,I.Cover,R.Total()})
        if (!std::isfinite(V)) return {};
    const float Day=std::clamp(I.Day,0.f,1.f);
    const float Direct=std::max({std::clamp(I.Sunward,0.f,1.f),ForestEye::Ramp(.08f,.26f,I.Open),
        ForestEye::Ramp(.001f,.007f,I.Centre),ForestEye::Ramp(.019f,.115f,I.Lit)});
    // Don't let the previous sheltered frame's eye response clip a new bright
    // opening: immediate protection, while the existing eye still settles.
    const float Safe=1.f-Direct;
    FAdjustment A;
    A.Exposure=std::min(std::clamp(Ceiling,0.f,4.f),std::clamp(R.Total(),0.f,4.f))*Safe;
    // Mixed-light views may retain deep shadows when global EV is capped by a
    // bright shaft. Offer modest LOCAL bilateral shadow compression only.
    // No additive fill, black lift, highlight/colour/energy or fog changes.
    const float Mixed=ForestEye::Ramp(.14f,.55f,I.Dark)*ForestEye::Ramp(.03f,.14f,I.Lit)*
        ForestEye::Ramp(.45f,.85f,I.Cover)*(1.f-ForestEye::Ramp(.32f,.55f,I.Open));
    A.ShadowContrastDelta=.08f*Mixed*Day*std::min(1.f,Ceiling/3.f);
    return A;
}
}
