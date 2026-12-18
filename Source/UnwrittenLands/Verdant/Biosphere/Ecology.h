#pragma once
#include "../../Landscape/RootedPatch.h"
#include "../../CoastFooting.h"
#include <optional>

// Read-only inputs to the existing Landscape writer. Island-local metres,
// normalized long-term conditions, no instantaneous weather or camera state.
namespace Verdant::Biosphere
{
using Mosaic::Herb;
using Coast::Ramp;
using Mosaic::Sat;
using Key = std::uint64_t;
constexpr int SpeciesCount = int(Herb::Count);

struct HerbMix
{
    // Zero = unavailable. A surveyed tile may legitimately contain no plants.
    std::uint32_t Revision{};
    std::array<std::uint16_t, SpeciesCount> Counts{};
};

enum class Source { Unknown, WindwardProxy, Geographic };
struct Site
{
    Mosaic::Patch Patch{};
    double Z{}, Bank{}, Salt{}, Sun{};
    Source Origin{};
    bool Valid() const
    {
        const auto& p=Patch;
        if ((Origin!=Source::WindwardProxy && Origin!=Source::Geographic) ||
            !std::isfinite(Z) || !std::isfinite(p.Grade) || p.Grade<0. ||
            !(std::abs(p.Aspect)<=1. && std::abs(p.Crest)<=1.)) return false;
        for (double v : {Bank,Salt,Sun,p.Stone,p.Soil,p.Drainage,p.Water,p.Wind,p.Warmth,
                         p.Canopy,p.Wood,p.Glade,p.Meadow,p.Bog,p.Dune,p.Bluff,p.Fell,p.Strand,p.Gully})
            if (!(v>=0. && v<=1.)) return false;
        return true;
    }
};

// Use the same survey as FWindwardStand::Site, with signed distance from
// the static channel edge and optional measured coastal distance. The cheap
// salt, warmth, soil and incident light estimates are artistic proxies.
inline Site Windward(const Coast::Field& f,double x,double y,double z,double east,double north,
                     double laplace,double crowns,double riverMetres,
                     std::optional<double> shoreMetres={})
{
    if (!std::isfinite(x+y+z+east+north+laplace+riverMetres) ||
        !(f.Radius>=256. && f.Radius<=1024. && f.Relief>=10. && f.Relief<=150.) ||
        !(std::abs(x)<=f.Radius && std::abs(y)<=f.Radius) ||
        !(crowns>=0. && crowns<=1.) || (shoreMetres && !std::isfinite(*shoreMetres))) return {};
    const double bank=1.-Ramp(.45,5.8,riverMetres);
    const auto p=Mosaic::Survey(f,x,y,z,east,north,laplace,bank,crowns);
    const auto surface=Coast::FootSurfaceAt(f,7,x,y,z,p.Grade);
    const double salt=std::max(surface.Damp,(1.-Ramp(.8,7.,z))*
        (shoreMetres ? 1.-Ramp(2.,32.,*shoreMetres) : surface.Sand));
    const double sun=Sat(.76+.20*p.Aspect-.12*p.Grade)*(1.-.86*p.Canopy);
    return {p,z,bank,salt,sun,Source::WindwardProxy};
}

struct Community
{
    double Forest, Clearing, Meadow, Wetland, Riparian, Shore, Alpine, Scree, Opening, Cover;
};

inline Community CommunityAt(const Coast::Field& f,double x,double y,const Site& s)
{
    const auto& p=s.Patch;
    const double region=f.Noise(x,y,117.,4320);
    const double grove=f.Noise(x,y,18.,4321);
    const double drift=f.Noise(x,y,3.8,4322);
    // Correlated openings and windthrow margins in the understorey only.
    // Actual crown cover still wins over the potential habitat.
    const double opening=Ramp(.12,.72,.75*grove+.32*drift+.24*region);
    const double low=1.-Ramp(.46,.78,p.Grade);
    const double cold=Sat(p.Fell+.42*(1.-Ramp(.16,.42,p.Warmth)));
    const double bank=s.Bank*low*(1.-.65*s.Salt);
    const double wet=Sat(.73*p.Bog*(1.-.74*p.Drainage)+.36*bank*p.Water);
    const double inland=(1.-s.Salt)*(1.-.82*cold);
    const double forest=Sat(.60*p.Wood+.70*p.Canopy)*inland*(1.-.49*opening);
    const double fringe=4.*p.Canopy*(1.-p.Canopy);
    const double gap=Sat(p.Glade+.64*fringe*(.4+.6*opening))*inland;
    const double grass=Sat(p.Meadow+.48*gap+.26*opening*(1.-p.Canopy))*inland;
    const double stone=Sat(.60*p.Stone+.4*p.Gully+.4*p.Bluff);
    const double shore=s.Salt*(1.-.8*stone);
    const double patch=Ramp(-.65,.56,.24*region+.40*grove+.82*drift);
    const double cover=Sat((.10+.68*forest+.54*grass+.36*gap+.55*wet+.78*bank+
        .50*shore+.20*cold+.19*stone)*low*(.28+1.13*patch)*(1.-.52*opening));
    return {forest,gap,grass,wet,bank,shore,cold,stone,opening,cover};
}

// Species follows the local niche even for satellites that cross a bank or
// leave a stand. A shared roll creates related plants within the clump.
struct Choice { Herb Kind; double Suitability; };

inline Choice Choose(const Site& s,const Community& c,double roll,Herb parent=Herb::Count)
{
    using H=Herb;
    const auto& p=s.Patch;
    const double moist=p.Water*(1.-.55*p.Drainage);
    const double shade=1.-s.Sun;
    const double duff=c.Forest*(.46+.54*shade);
    const double nurse=parent==H::Deadfall ? 3.8 : 1.;
    const double herbs=p.Soil*(1.-.68*c.Scree);
    const double light=s.Sun*(.7+.3*p.Warmth);
    const double meadow=c.Meadow*light*(1.-.78*c.Wetland)*herbs;
    const double margin=c.Clearing*(1.-p.Wind)*herbs;
    const double bank=c.Riparian*(.48+.52*moist);
    const std::array<double,SpeciesCount> scores{
        1.8*duff*moist*herbs, (.62*duff+.68*margin)*moist,
        .48*duff*moist*moist*nurse, (duff+.34*c.Scree*shade)*moist*nurse,
        .54*duff*(1.-.55*moist),
        parent==H::Count ? .26*c.Forest*(.32+c.Opening+p.Wind) : 0.,
        .50*duff*herbs+.56*margin, .57*margin*light*(1.-c.Opening),
        .87*meadow*(1.-moist), 1.26*meadow*moist+.27*margin*light,
        meadow*(.28+p.Warmth), .66*meadow*(.45+p.Wind)+.68*c.Alpine*(1.-c.Scree),
        1.34*c.Wetland+.86*bank, 1.62*bank*light*(1.-.73*p.Wind)+.65*c.Wetland*moist,
        1.6*c.Shore*(.44+p.Wind), .42*c.Scree+.26*s.Salt*p.Stone+.08*c.Alpine};
    double sum=0.;
    for (double w:scores) sum+=w;
    if (!(sum>0.)) return {H::Count,0.};
    double target=roll*sum;
    for (int k=0;k<SpeciesCount;++k)
        if ((target-=scores[k])<0.) return {H(k),scores[k]/sum};
    return {H::Count,0.};
}
}
