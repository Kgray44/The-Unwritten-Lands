#pragma once
#include "RootedPatch.h"

namespace Mosaic
{
// Reuse low turf slots on the sunlit fringe of a clearing. The first
// two members of a clump stay short, including in the brightest patches.
// Moist shoulders carry rosebay, dry openings yarrow and oat seed heads.
struct Flowering
{
    Herb Kind;
    double Height;
    bool Tall;
};

inline Flowering GladeEdge(const Coast::Field& f,double x,double y,double z,
                           double crowns,int member,double roll,double size)
{
    const auto low=roll<.51 ? Herb::Fescue : crowns>.57 ? Herb::Litter : Herb::Sorrel;
    const double open=Coast::PathCover(x,y);
    const Flowering tuft{low,low==Herb::Litter ? .91 : .21+.43*open,false};
    if (member<2 || open<.61 || x*x+y*y<9. || z<2. || crowns>=.60) return tuft;
    const double soil=f.Noise(x,y,13.,56);
    const double sun=1.-Ramp(.14,.60,crowns);
    const double shelter=Ramp(-.53,.36,f.Noise(x,y,5.8,871)+.36*soil);
    const double recess=Ramp(2.,4.7,z)*(1.-Ramp(.33,.82,z/f.Relief));
    const double chance=sun*recess*Ramp(.61,.96,open)*(.23+.72*shelter);
    if (roll>=chance) return tuft;
    const double damp=.60*f.Noise(x,y,52.,12)+.4*soil;
    const double drift=f.Noise(x,y,7.4,872)+.7*damp;
    const double jitter=.32*(size-.5);
    const auto kind=drift+jitter>.18 && damp>-.21 ? Herb::Fireweed :
        drift+jitter<-.29 ? Herb::Oat : Herb::Yarrow;
    return {kind,.63+.24*size+.12*shelter,true};
}
}
