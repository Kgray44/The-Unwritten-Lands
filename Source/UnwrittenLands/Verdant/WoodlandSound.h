#pragma once
#include <algorithm>
#include <cmath>
#include "Ecoregions/Community.h"

namespace Verdant::Sound
{
// A single short layer over an existing supported footstep. Index 0/1 are
// curled and folded leaves, 2 is needle drag and 3 is a dry twig fracture.
struct SoleDetail
{
    int Clip=-1;
    float Gain=0.f,Pitch=1.f;
};
inline SoleDetail Sole(double leaves,double needles,double broken,double moss,double wet,
                       double dryGround,double depthCm,double roll,double variation)
{
    for (double v:{leaves,needles,broken,moss,wet,dryGround,roll,variation})
        if (!(v>=0. && v<=1.)) return {};
    const double litter=leaves+needles;
    if (!(depthCm<=0.) || !std::isfinite(depthCm) || litter<.025 || dryGround<.12) return {};
    const double cover=std::min(1.,litter*1.9);
    const double gain=cover*dryGround*(1.-wet)*(1.-.46*moss);
    if (gain<.065) return {};
    const double fracture=.25*broken*(1.-wet);
    if (roll<fracture) return {3,float(.62*gain),float(.82+.35*variation)};
    // Vary species in proportion to actual deposits at this foot.
    const bool broad=(roll-fracture)*litter<leaves*(1.-fracture);
    return {broad ? int(variation>=.5) : 2,float((broad ? .48 : .31)*gain),
            float(.91+.23*variation-.16*wet)};
}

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
// One listener sample. Optical shade gates both sends so a treeless
// patch cannot become muffled on the strength of a regional label alone.
struct ShelterGain { float Wind=1.f,Surf=1.f; };
inline ShelterGain UnderTrees(double shade,const Ecoregions::Community& c,float beach)
{
    if (!(shade>0. && shade<=1.)) return {};
    const double intact=1.-.83*c.Weight(Ecoregions::Family::Storm);
    const double baffle=shade*c.Closure*(.4+.6*c.Age)*intact;
    const double lee=shade*(.5+.5*c.Shelter)*(1.-.52*c.Exposure);
    const double inland=(1.-c.Salt)*(1.-std::clamp(beach,0.f,1.f));
    return {float((1.-.42*lee)*(1.-.26*baffle)),
            float((1.-.47*shade*inland)*(1.-.34*baffle*inland))};
}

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
