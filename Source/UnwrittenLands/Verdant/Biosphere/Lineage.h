#pragma once
#include "../Ecoregions/Community.h"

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
    return w.Valid() && w.Field.Seed==204 && w.Field.Radius==512. && w.Field.Relief==84. &&
        w.Producer==0x54530116u && w.Digest==0xcdc194a5u;
}

inline Coast::Field EcologyField(const World& w)
{
    auto field=w.Field;
    field.Seed=Coast::Scramble(field.Seed^w.Producer^w.Digest^0xbd39ac67u);
    return field;
}

// Maximise sheltered, regenerating gullies and exposed ribs with breaks at
// meadow cores. Soil, root, water and external masks still veto every offer.
// Compute once per accepted site, never use live weather or the current view.
struct Habitat
{
    double Enclosure,Open,Pioneer,Lee,Evergreen;
};
inline Habitat Pressure(const World& w,double x,double y,const Site& site)
{
    using F=Ecoregions::Family;
    static_assert(Ecoregions::Revision==1);
    const auto c=Ecoregions::Sample(w,x,y,site);
    if (!c) return {0.,1.,0.,0.,0.};
    const double open=c->Weight(F::Meadow)+c->Weight(F::Clearing)+c->Weight(F::Marsh)+
                      c->Weight(F::Alpine)+c->Weight(F::Dune)+c->Weight(F::RockyCoast);
    const double young=c->Weight(F::Young)+.6*c->Weight(F::Storm);
    const double gully=Coast::Ramp(-.016,.052,site.CurvaturePerM);
    const double lee=std::clamp(.60*c->Shelter+.55*gully+.17*site.Soil-.21*c->Exposure,0.,1.);
    const double evergreen=std::clamp(.13+.68*c->Conifer+.40*c->Exposure-.23*c->Wetwood,0.,1.);
    return {std::clamp(.46*c->Closure+.42*c->Density+.28*lee+.39*young,0.,1.),
            std::clamp(open,0.,1.),std::clamp(c->Pioneer+.44*young,0.,1.),lee,evergreen};
}
inline double Edge(double inherited,const Habitat& h)
{
    return std::clamp(.60*inherited+.46*h.Enclosure+.16*h.Lee,0.,1.)*
           (1.-.90*Coast::Ramp(.31,.86,h.Open));
}
}
