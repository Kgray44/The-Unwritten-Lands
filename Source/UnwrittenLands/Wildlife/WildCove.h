#pragma once
#include "WildEcology.h"
#include "../ExpeditionMode.h"
#include "../Verdant/Biosphere/Regional.h"
#include "../Verdant/Terra/CoveArrival.h"
#include "../Verdant/Terra/UplandsStudy.h"
#include "../Verdant/Terra/Corries.h"
#include "../Verdant/Terra/Aretes.h"

namespace Wilds::Cove
{
namespace Valley=Terra::Valley;
namespace Regional=Verdant::Biosphere::Regional;
static_assert(Valley::Recipe==8 && Valley::CoveRevision==Regional::EastCove);

// Allow the wildlife patch to land before Core enables the second argument.
// A one-argument policy can only admit its existing habitats.
template<class Version>
constexpr bool Policy(Version recipe,bool trial)
{
    if constexpr (requires {Unwritten::Expedition::HasHabitat(recipe,trial);})
        return Unwritten::Expedition::HasHabitat(recipe,trial);
    else return Unwritten::Expedition::HasHabitat(recipe);
}

inline bool Reference(const Valley::World* world,int revision)
{
    // Core owns world selection. ReadyValley has already checked the live
    // recipe, owner and field. Use Terra's exact seed/producer/digest pairs.
    if (!world || !world->Valid() || revision!=1) return false;
    if (world->Producer==Valley::Aretes::Producer)
        return Valley::Aretes::Matches(world->Field,Valley::Recipe,world->Producer,world->Digest);
    if (world->Producer==Valley::Corries::Producer)
        return Valley::Corries::Matches(world->Field,Valley::Recipe,world->Producer,world->Digest);
    if (world->Producer==Valley::Uplands::Producer || world->Producer==Valley::Drumlins::Producer)
        return Valley::Uplands::Matches(world->Field,Valley::Recipe,world->Producer,world->Digest);
    return Valley::Arrival::Matches(world->Field,Valley::Recipe,world->Producer,world->Digest);
}

// Match the retained fir contribution in FWindwardStand::Cover. Only
// physical roots enter this estimate, including after a visual replacement.
inline double Shade(double metres)
{
    return .56*(1.-Ramp(1.,6.6,metres));
}

struct Support
{
    double Z,Grade,Shade,Grass;
    bool Dry;
};

// Terra provides continuous soil and drainage proxies. Biosphere owns
// habitat transitions. Dryness, elevation and footing come from the carved
// surface, never from the proxy channel or an uncarved triangle.
inline std::optional<SiteConditions> Read(const Valley::World& world,double x,double y,Support s)
{
    if (!s.Dry || !std::isfinite(s.Z) || !(s.Grade>=0. && std::isfinite(s.Grade)) ||
        !(s.Grass>=0. && std::isfinite(s.Grass)) || !(s.Shade>=0. && s.Shade<=1.)) return {};
    const auto site=world.At(x,y);
    if (!site || !(site->NormalZ>0.)) return {};
    const auto h=Regional::Describe(world.Field,x,y,Regional::FromValley(*site),s.Z,s.Shade);
    if (!h.Ground.Valid()) return {};
    const auto& p=h.Ground.Patch;
    const auto& b=h.Biome;
    const double forage=Mosaic::Sat(b.Meadow+.62*b.Clearing+.28*b.Riparian);
    const double cover=Mosaic::Sat(.52*b.Cover+.35*forage+.13*p.Soil);
    SiteConditions c{};
    c.Trees=b.Forest;
    c.Grass=Mosaic::Sat(s.Grass*cover)*(1.-h.Ground.Salt)*(1.-b.Alpine);
    c.Food=forage*(.48+.32*p.Warmth+.20*h.Ground.Sun)*(1.-.62*b.Scree);
    c.Shelter=Mosaic::Sat(.12+.48*b.Forest+.22*b.Cover+.18*(1.-p.Wind));
    c.Slope=s.Grade;
    c.Water=Mosaic::Sat(b.Riparian+.55*b.Wetland)*(.45+.55*p.Water);
    c.Disturbance=1.-Coast::PathCover(x,y);
    return c;
}

inline bool Fitted(int points,int reach,double rate)
{
    return points>=2 && reach>=0 && reach<points-1 && rate>0. && std::isfinite(rate);
}
}
