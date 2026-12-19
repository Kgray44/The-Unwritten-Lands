#pragma once
#include <algorithm>
#include <cmath>
#include "Ecoregions/Community.h"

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

// Regional texture modulates measured voices. A bare, treeless site cannot
// acquire a broadleaf sound, and rain still silences brittle leaf crunch.
inline Mix Listen(const Habitat& site,const Ecoregions::Community& region)
{
    Mix out=Listen(site);
    out.Grass=std::lerp(out.Grass,region.Grass*(1.f-out.Wood),.35f);
    out.Broadleaf*=.55f+.45f*region.Rustle;
    out.Upland=std::lerp(out.Upland,region.Exposure*(1.f-out.Wood)*
        float(std::clamp((site.Height-24.)/40.,0.,1.)),.35f);
    out.Cushion+=.42f*region.Mud*(1.f-out.Cushion);
    out.Crackle*=.52f+.48f*region.Crunch;
    return out;
}
}
