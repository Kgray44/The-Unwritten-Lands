#pragma once
#include "../CoastField.h"
#include <algorithm>
#include <cmath>

namespace Verdant::Hillside
{
// A nursery response for established slope adults. Separate broad pockets
// from exposed ribs. An adult ticket is never a grant for its children.
inline double Chance(double exposure,double maturity,double patch)
{
    if (!(exposure>=0. && exposure<=1. && maturity>=0. && maturity<=1. &&
          patch>=-1. && patch<=1.)) return 0.;
    const double flank=1.-Coast::Ramp(.32,.71,exposure);
    return .32*flank*Coast::Ramp(.09,.59,maturity)*Coast::Ramp(-.51,.32,patch);
}

inline bool Seed(const Coast::Field& f,unsigned digest,int u,int v,double x,double y,
                 double exposure,double maturity)
{
    return Coast::Unit(digest,u,v,46210u)<Chance(exposure,maturity,
        f.Noise(x,y,26.,digest^0x51c178d9u));
}

inline bool Room(double shade,double duff,double renewal,double normalZ,double channel,double coast,
                 double opening,double alpine,double coastCover,double draw)
{
    for(double v:{shade,duff,renewal,normalZ,opening,alpine,coastCover,draw})
        if (!(v>=0. && v<=1.000001)) return false;
    // Stop short of the bank treatment and exposed shoulders. Preserve a
    // genuine open patch. A map-level edge needs local litter and crowns.
    if (!(channel>24. && coast>14. && normalZ>=.887 && normalZ<1. &&
          opening<.67 && alpine<.35 && coastCover<.26 && shade>.14 && duff>.10)) return false;
    const double grade=std::sqrt(1.-normalZ*normalZ)/normalZ;
    const double slope=Coast::Ramp(.06,.19,grade)*(1.-Coast::Ramp(.41,.52,grade));
    const double window=Coast::Ramp(.12,.40,shade)*(1.-Coast::Ramp(.72,.96,shade));
    const double edge=1.-Coast::Ramp(.36,.67,opening);
    return draw<slope*window*edge*std::clamp(.39+.77*renewal+.38*duff,0.,1.);
}
}
