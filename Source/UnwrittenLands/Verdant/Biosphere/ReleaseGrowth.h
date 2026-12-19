#pragma once
#include "CanopyLayer.h"

namespace Verdant::Biosphere::Woodland
{
// Fresh worlds only, before harvesting any derived small-plant locations.
// Keep the entire event and initial A35 prefix. In newly released pockets
// a second generation can establish closer to adults inside real gaps
// beneath lifted crowns. Reuse the A35 display, support and pressure rules.
class ReleaseGrowth
{
    using Plan=GapSaplings;
    using Row=Plan::Row;
    using Choice=Plan::Choice;
    friend class GapSaplings;
    const CanopyLayer& First;
    const Canopy& Trees;
    const World& Land;
    Plan Growth;
    std::uint64_t Prefix{};
    std::size_t Capacity{};

    auto Nearby(double x,double y) const {return First.Nearby(x,y);}
    bool OpenFloor(double x,double y,double edge) const
    {
        return First.OpenFloor(x,y,edge) && First.Plan.Free(x,y,edge);
    }
    auto Separated(const Row& q,double edge) const {return First.Separated(q,edge);}

    // No camera or distance-to-player term. Regeneration pulses persist
    // over several adult spacings. Outside woodland tongues, leave the
    // existing vegetation alone even where isolated tree roots would fit.
    static std::optional<Choice> Select(const World& w,const Site& s,const Stem& parent,
        const Floor& f,unsigned adults,double x,double y,double establish,double choose)
    {
        using F=Ecoregions::Family;
        using Coast::Ramp;
        const auto region=Ecoregions::Sample(w,x,y,s,f.Shade);
        if (!region) return {};
        const auto& r=*region;
        if (r.Salt>.20 || r.Flood>.66 || r.TemperatureC<2. || s.Soil<.36 ||
            s.Moisture<.18 || s.Moisture>.79 || f.Shade>.965) return Choice{};
        const auto weight=[&](F family){return double(r.Weight(family));};
        const double preserve=Unit(weight(F::Meadow)+weight(F::Clearing)+weight(F::Alpine)+
                                   weight(F::Dune)+weight(F::Marsh)+weight(F::RockyCoast));
        const double juvenile=Unit(weight(F::Young)+.63*weight(F::Storm)+.5*f.Breakage);
        const double deep=Unit(weight(F::OldGrowth)+weight(F::Mossy));
        const double forest=Ramp(.32,.60,r.Closure)*Ramp(.22,.48,r.Density)*(1.-preserve);
        const double seedTrees=Ramp(1.,4.,adults);
        const double target=Unit(forest*(.76+.43*r.Shrub+.38*juvenile+.38*seedTrees));
        if (target<.14) return Choice{};
        const auto salt=Coast::Scramble(w.Producer^0x7e14b5d1u);
        const double grove=w.Field.Noise(x,y,37.,salt);
        const double opening=w.Field.Noise(x+9.*grove,y,11.,salt+1);
        const double phase=.68*grove+.32*opening+.44*juvenile+.18*f.Regrowth-.37*deep;
        const double patch=Ramp(-.49,.03,phase);
        const double establishRate=target*patch*Unit(.56+.58*s.Soil+.33*r.Shelter-.29*r.Exposure);
        if (establish>=establishRate) return Choice{};

        // Select the leading species of each pocket with a smaller local
        // seed-source contribution. Preserve open floors below old crowns.
        const double light=Unit(.71*f.Sun+.29*r.Solar);
        const double moisture=Unit(.67*s.Moisture+.33*r.Moisture);
        const double needle=Unit(r.Conifer+.21*(parent.Form/100==1)+.29*f.Needles);
        const double fir=(.22+.74*needle+.41*juvenile+.28*(1.-moisture))*(.83+.17*light);
        const double hemlock=(.15+.42*needle+.73*moisture+.52*deep)*
                             (.21+.62*r.Shelter+.46*f.Shade)*(1.-.61*r.Exposure);
        const double birch=(.11+.32*r.Hardwood+.72*r.Pioneer+.42*r.Wetwood+.58*juvenile)*
                           (.14+.86*light)*(.33+moisture);
        const double mix=Unit(.64*choose+.36*(.5+.5*w.Field.Noise(x,y,12.,salt+2)));
        const double pick=mix*(fir+hemlock+birch);
        const auto* art=Arbor::Midstory::Find(pick<fir ? 111u : pick<fir+hemlock ? 112u : 311u);
        if (!art || !art->Decorative || art->StemRadiusM>.028 || art->BranchM<=0.) return {};
        // More suppressed, smaller trees in maturing stands. Only use
        // sizes inside Arbor's tested uniform range. No new collision.
        const double top=std::min(art->MaxScale,.95+.11*juvenile+.04*light);
        if (top<art->MinScale) return {};
        return Choice{art->Code,art->MinScale,top,art->RootM,art->RadiusM,
                      art->MaxGrade,art->ReliefM,art->BranchM};
    }
public:
    explicit ReleaseGrowth(const CanopyLayer& established):
        First(established),Trees(established.Trees),Land(established.Land){}
    ReleaseGrowth(const ReleaseGrowth&)=delete;
    ReleaseGrowth& operator=(const ReleaseGrowth&)=delete;

    // The owner holds the same untouched prefix, all V6 approvals and a
    // distinct immutable recipe token. Prior count includes the first A35.
    bool Begin(std::uint64_t prefix,std::uint64_t token,std::size_t kept)
    {
        const auto rows=First.Resolve(prefix);
        if (Growth.Token || Growth.Failed || !token || prefix==token || First.Retained || !rows ||
            kept<rows->size() || kept>Regeneration::MaxPrior) return Growth.Stop();
        Prefix=prefix;
        Growth.Token=token;
        Growth.Recipe=Select;
        Growth.Allocate(Trees.Count());
        Capacity=Regeneration::MaxPrior-kept;
        return true;
    }
    bool Current(std::uint64_t token) const
    {
        return token && Growth.Token==token && !Growth.Failed && First.Current(Prefix) && First.Ready();
    }
    bool Ready() const {return Growth.Token && !Growth.Failed && Growth.Cursor==Growth.Count;}
    template<class Contact>
    bool Step(std::uint64_t token,const Contact& external,unsigned budget)
    {
        if (!budget || !Current(token)) return Growth.Stop();
        for (;budget && Growth.Cursor<Growth.Count;--budget,++Growth.Cursor)
        {
            if (!Growth.Family<true>(*this,First.Stems[Growth.Cursor].Tree,external) ||
                Growth.Rows.size()>Capacity) return Growth.Stop();
        }
        return true;
    }
    std::optional<std::span<const Row>> Resolve(std::uint64_t token) const
    {
        if (!Current(token) || !Ready()) return {};
        return std::span<const Row>(Growth.Rows);
    }
    const auto& Stats() const {return Growth.Stats();}
    std::size_t Bytes() const {return sizeof(*this)-sizeof(Growth)+Growth.Bytes();}
};
}
