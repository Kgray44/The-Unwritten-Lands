// LL03 offline study. Never assumes a shade pocket is a traversable cave.
// XY in metres, X points out of the bank. Z is the original walking floor.
// A future caller must check the whole volume and crest for bodies, sight
// blockers, water and occupied structures. No recipe or runtime override.
#pragma once
#include "../../Source/UnwrittenLands/Landscape/Mosaic.h"

namespace Mosaic
{
struct Refuge
{
    double Floor=0.,Rise=0.,Space=0.,Roughness=0.,Merit=0.;
};

// Trial roof spans local X [-backing,1.8], Y [-2.8,2.8], Z [3.1,3.9].
// The ground provides a rear bearing. Flanking buttresses sit outside the
// 3.2 m wide central aperture. This only surveys terrain for a possible fit.
template<class Surface>
inline Refuge InspectShelf(const Surface& z,double seaLimit,double rock,double exposure,double backing=4.5)
{
    if (backing!=4.5 && backing!=5.5) return {};
    const double floor=z(0.,0.);
    if (!std::isfinite(floor+seaLimit+rock+exposure) || floor<seaLimit || floor>18. ||
        seaLimit<1.5 || rock<.35 || exposure<0. || exposure>1.) return {};
    double peak=floor,rough=0.,rise=1e6;
    for (double y:{-2.6,-1.3,0.,1.3,2.6})
    {
        const double rear=z(-backing,y);
        if (!std::isfinite(rear) || rear-floor<3.95) return {};
        rise=std::min(rise,rear-floor);
    }
    for (int iy=-4;iy<=4;++iy)
    {
        const double y=.4*iy;
        double last=0.;
        for (int ix=-2;ix<=14;++ix)
        {
            const double x=.5*ix;
            const double h=z(x,y);
            if (!std::isfinite(h) || h<seaLimit) return {};
            if (ix>-2) rough=std::max(rough,2.*std::abs(h-last));
            if (iy>-4)
            {
                const double across=z(x,y-.4);
                if (!std::isfinite(across)) return {};
                rough=std::max(rough,2.5*std::abs(h-across));
            }
            if (rough>.48) return {};
            if (ix<=4)
            {
                if (std::abs(h-floor)>.46) return {};
                peak=std::max(peak,h);
            }
            last=h;
        }
    }
    for (double side:{-1.,1.})
    for (double y:{1.8,2.3,2.8})
    for (double x:{-.8,0.,.8})
    {
        const double foot=z(x,side*y);
        if (!std::isfinite(foot) || foot<seaLimit || std::abs(foot-floor)>.71) return {};
    }
    const double clearance=3.1-(peak-floor);
    const double score=.28*Sat(rock)+.22*Ramp(3.95,8.,rise)+.32*(1.-Ramp(.05,.48,rough))
                       +.18*(1.-exposure);
    return {floor,rise,clearance,rough,score};
}
}
