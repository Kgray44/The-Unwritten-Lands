#pragma once
#include "WildEcology.h"

// Optional, detached Landscape trial. Its result cannot change the v1
// census. A recipe promotion requires an explicit host version boundary.
#if __has_include("Landscape/Mosaic.h")
#include "Landscape/Mosaic.h"
#include <optional>
namespace Wilds
{
struct Forage
{
    double Flowers=0.,Graze=0.,Fruit=0.,Browse=0.,Reed=0.;
    // Estimate composition of the patch, not a count of visible instances.
    // Use the provider's same succession and light model in every view.
    static Forage Estimate(const Mosaic::Patch& p,double bank)
    {
        Forage f;
        constexpr int n=32;
        for (int i=0;i<n;++i)
        {
            using H=Mosaic::Herb;
            const auto species=Mosaic::Understory(p,1.-p.Canopy,bank,(i+.5)/n);
            switch (species)
            {
            case H::Yarrow: case H::Fireweed: f.Flowers+=1./n; break;
            case H::Fescue: case H::Oat: case H::Lyme: f.Graze+=1./n; break;
            case H::Bilberry: f.Fruit+=1./n; break;
            case H::Sapling: case H::Sorrel: f.Browse+=1./n; break;
            case H::Sedge: case H::Reed: f.Reed+=1./n; break;
            default: break;
            }
        }
        return f;
    }
};

inline std::optional<double> HabitatTrial(Species type,const Mosaic::Patch& p,
                                          double bank,double pressure)
{
    // Neither a damp meadow nor a wetness texture is a water column.
    if (type>=Count || type==Gull || type==Trout) return {};
    for (double v:{bank,pressure,p.Canopy,p.Soil,p.Water,p.Wind,p.Meadow,p.Wood,p.Glade,
                   p.Stone,p.Bog,p.Fell,p.Gully,p.Dune,p.Warmth,p.Strand})
        if (!(v>=0. && v<=1.)) return {};
    if (!(std::isfinite(p.Grade) && p.Grade>=0.)) return {};
    const auto f=Forage::Estimate(p,bank);
    SiteConditions c{};
    c.Trees=p.Canopy;
    c.Grass=Mosaic::Sat(p.Meadow+.45*p.Glade+.75*f.Reed);
    c.Slope=p.Grade;
    c.Shelter=Mosaic::Sat(.12+.57*p.Canopy+.38*f.Browse+.33*f.Reed+.31*(1.-p.Wind));
    c.Water=std::max(bank,p.Water*p.Bog);
    c.Disturbance=pressure;
    switch (type)
    {
    case Copper: c.Food=Mosaic::Sat(f.Flowers*3.8)*(.35+.65*p.Warmth); break;
    case Rabbit: c.Food=Mosaic::Sat(2.5*f.Graze+f.Browse+.8*f.Flowers); break;
    case Raccoon: c.Food=Mosaic::Sat(3.*f.Fruit+.26*c.Water); break;
    case Deer: c.Food=Mosaic::Sat(f.Graze+2.4*f.Browse+1.5*f.Fruit); break;
    case Horse: c.Food=Mosaic::Sat(2.8*f.Graze+.22*f.Browse); break;
    default: break;
    }
    return Fitness(type,c);
}
}
#endif
