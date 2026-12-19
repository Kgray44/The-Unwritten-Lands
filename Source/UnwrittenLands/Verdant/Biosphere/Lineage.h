#pragma once
#include "../Ecoregions/StandPressure.h"

namespace Verdant::Biosphere::Lineage
{
// Fresh Ridge only. A recipe parameter for existing Grow, Belt and Freeze.
// Neither the height field nor the public seed is changed. Never dispatch by
// terrain alone on load. The caller must select this edition explicitly.
using World=Terra::Valley::World;
using Site=Terra::Valley::Site;
inline constexpr unsigned Revision=1;
inline bool Eligible(const World& w)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor) return false;
#endif
    return w.Valid() && w.Field.Seed==204 && w.Field.Radius==512. && w.Field.Relief==84. &&
        w.Producer==0x54530116u && w.Digest==0xcdc194a5u;
}

// Restrict the salt to the revision actually tested. A future edition
// must choose another domain before changing any acceptance predicate.
inline constexpr unsigned Domain=0xbd39ac67u;
static_assert(Revision==1);
inline constexpr double GuardM=.024;
inline Coast::Field EcologyField(const World& w)
{
    auto field=w.Field;
    field.Seed=Coast::Scramble(field.Seed^w.Producer^w.Digest^Domain);
    return field;
}

// Maximise sheltered, regenerating gullies and exposed ribs with breaks at
// meadow cores. Soil, root, water and external masks still veto every offer.
// Compute once per accepted site, never use live weather or the current view.
using Habitat=Ecoregions::Regional::Stand;
inline Habitat Pressure(const World& w,double x,double y,const Site& site)
{
    static_assert(Ecoregions::Revision==1 && Ecoregions::Regional::Revision==1);
    const auto c=Ecoregions::Sample(w,x,y,site);
    constexpr Habitat closed{0.,1.,0.,0.,0.,0.,0.};
    if (!c) return closed;
    const auto s=Ecoregions::Regional::Pressure(w,x,y,site,*c);
    if (!s) return closed;
    return {s->Enclosure,s->Open,s->Pioneer,s->Lee,s->Evergreen,s->Mature,s->Fallen};
}
inline double Edge(double inherited,const Habitat& h)
{
    if (h.Open>=.80 || inherited<=0.) return 0.;
    return std::clamp(.60*inherited+.46*h.Enclosure+.16*h.Lee,0.,1.)*
           (1.-.90*Coast::Ramp(.31,.86,h.Open));
}
}
