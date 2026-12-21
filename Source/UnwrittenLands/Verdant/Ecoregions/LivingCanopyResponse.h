#pragma once
#include "LivingCanopy.h"

namespace Verdant::Ecoregions::LivingCanopy
{
// Apply once to the optional NEW outward growth allowed by the eight
// directional light/space tests. Never multiply existing geometry, alpha,
// wind or a registered footprint. Missing stand is neutral at the caller.
inline double Release(const Stand& s)
{
    using Coast::Ramp;
    const double growth=.50*s.Density+.21*s.Shelter+.18*s.Soil+.11*(1.-s.Broken);
    const double recover=s.Dated?Ramp(.04,.28,s.OldGap)*(1.-s.RecentGap):0.;
    return W::Unit((.22+.78*Ramp(.16,.74,growth+.12*recover))*
        (1.-Ramp(.25,.84,s.Opening))*(1.-.66*s.RecentGap));
}

// LL retains the original colony, water, bank and support checks. Preserve
// every zero (especially established meadow and shoreline exclusions).
template<class Reading>
Reading Floor(const Stand& s,const W::Floor& parent,Reading bias)
{
    using W::Unit;
    const double recruit=Unit(1.6*s.Understory+.37*parent.Regrowth);
    const double dark=parent.Shade*s.Density*(s.Mature+.48*s.Young);
    const double moist=s.Soil*(.42+.58*parent.Moss);
    const double edge=1.-.75*s.Opening;
    bias.Fronds=Unit(bias.Fronds*edge*(.80+.57*recruit+.29*moist-.48*dark));
    bias.Short=Unit(bias.Short*edge*(.84+.48*dark-.62*recruit));
    bias.Bank=Unit(bias.Bank*(.90+.19*moist+.12*recruit));
    return bias;
}

struct Mix
{
    float Wind,Surf,Broadleaf;
};
// Retain the host's gust, contact, response times and existing beach and
// active ocean controls. Only temper the established inland bed. Canopy
// shelter is not a replacement for measured directional occlusion.
inline Mix Listen(const Stand& s,float wind,float surf,float leaves,double beach,bool ocean)
{
    const double baffle=s.Density*(.38+.62*s.Shelter)*(1.-s.Opening);
    const double established=baffle*(.68+.32*s.Mature);
    const double mix=1.+.58*established*(.50-s.Evergreen);
    return {float(wind*(1.-.24*baffle)),
        ocean?surf:float(surf*(1.-.30*established*(1.-W::Unit(beach)))),
        float(W::Unit(leaves*mix))};
}
}
