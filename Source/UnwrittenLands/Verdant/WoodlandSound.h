#pragma once
#include <algorithm>
#include <cmath>

namespace Verdant::Sound
{
// Listener-local targets for the existing wind, surf and tread voices.
// Shade and litter are read from the accepted trees, independently of LOD.
struct Habitat
{
    double Shade, Needles, Leaves, Moss, Wet, Exposure, Height, Meadow;
};
struct Mix
{
    float Wood, Grass, Broadleaf, Upland, Cushion, Crackle;
};
inline Mix Listen(const Habitat& site)
{
    const auto unit=[](double x){return float(std::clamp(x,0.,1.));};
    const float wood=unit(site.Shade*.84+std::max(site.Needles,site.Leaves)*.48);
    const float grass=unit(site.Meadow)*(1.f-wood);
    const float broad=unit(site.Leaves*1.65)*wood;
    const float upland=unit((site.Height-24.)/40.)*unit(site.Exposure)*(1.f-wood);
    const float cushion=unit(.7*site.Moss+.48*site.Needles+.20*site.Wet);
    const float crackle=unit(site.Leaves*1.75)*(1.f-unit(site.Wet));
    return {wood,grass,broad,upland,cushion,crackle};
}
}
