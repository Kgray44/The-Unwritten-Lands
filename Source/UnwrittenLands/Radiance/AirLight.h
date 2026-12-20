#pragma once

#include <algorithm>
#include <cmath>

namespace Radiance
{
// Presentation only, for airborne vertices of an existing two-sided lit fan.
// Preserve the caller's normal, geometry, fade, and zero emissive alpha.
enum class EAirKind { None, Dust, Pollen, Tuft, Drop };

template<class T>
T AirLight(EAirKind Kind, T RGB, double Access, double TowardSun, double Amount=1.)
{
    if (!(Amount>0.) || !std::isfinite(Amount) || !std::isfinite(Access) ||
        !std::isfinite(TowardSun)) return RGB;

    // Access already contains sun height, intensity and local shelter.
    // Blade supplies incidence and pigment. Do not multiply incidence again.
    double Shade, Lift;
    switch (Kind)
    {
    case EAirKind::Dust:   Shade=.37; Lift=.61; break;
    case EAirKind::Pollen: Shade=.44; Lift=.78; break;
    case EAirKind::Tuft:   Shade=.68; Lift=.56; break;
    case EAirKind::Drop:   Shade=.83; Lift=.42; break;
    default: return RGB;
    }
    const double Sun=std::clamp(Access,0.,1.);
    // TowardSun is dot(unit(particle-eye), direction to sun), in one space.
    // Broad forward response, with zero slope across the side-lit boundary.
    const double C=std::clamp(TowardSun,0.,1.);
    const double Forward=C*C*C*C;
    const double Gain=Shade+(1.-Shade)*Sun;
    const double Highlight=Lift*Sun*Forward;
    const double Blend=std::min(Amount,1.);
    const auto Channel=[=](double Value,double Weight)
    {
        // Approach the available headroom. Preserve true zero, bright tips
        // and the ochre colour of pollen. Final hardware lighting stays live.
        const double Target=Value*(Gain+Weight*Highlight*(1.-Value));
        return Value+(Target-Value)*Blend;
    };
    RGB.X=Channel(RGB.X,1.);
    RGB.Y=Channel(RGB.Y,1.);
    RGB.Z=Channel(RGB.Z,Kind==EAirKind::Pollen ? .44 : 1.);
    return RGB;
}
}
