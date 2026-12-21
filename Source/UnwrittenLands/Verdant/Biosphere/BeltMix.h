#pragma once
#include "Belt.h"

namespace Verdant::Biosphere::Woodland
{
// Optional fresh recipe only. The slope library must qualify the same
// upright proxy, motion and .52 full-footprint slope for each species.
// Build this before publishing parents, litter, wildlife or undergrowth.
// A different species has the same anchor, but not the same habitat.
class BeltMix
{
    friend class BankStand;
    friend class Interlock;
public:
    using Row=Belt::Row;
    static constexpr auto MaxRows=Belt::MaxRows;
    static constexpr auto SlopeLimit=Belt::SlopeLimit;
    struct Counts : Belt::Counts
    {
        unsigned Gale{},Vault{},Reach{},Lantern{},WiderVeto{};
    };

    const Counts& Stats() const {return Tally;}
    std::span<const Row> Rows() const {return Complete ? std::span<const Row>(Stand) : std::span<const Row>{};}

    template<bool Independent=false,class Mask>
    bool Build(const World& w,double density,const Mask& clear,bool slope)
    {
        if (Started || !slope) return false;
        Started=true;
        // Copy the accepted slope deck. Earlier and gentle-ground stands
        // remain exact. Never relax the previous 1.15 m support or mask.
        {
            Belt base;
            if (!base.Build<Independent>(w,density,clear,true)) return false;
            static_cast<Belt::Counts&>(Tally)=base.Stats();
            Stand.assign(base.Rows().begin(),base.Rows().end());
        }
        std::vector<unsigned> index(Side*Side);
        std::vector<std::uint64_t> ranked;
        ranked.reserve(Tally.Slopes);
        const auto domain=Independent ? Lineage::EcologyField(w).Seed : w.Field.Seed;
        const auto seed=Coast::Scramble(w.Producer^domain^0x95ade351u);
        for (unsigned k=0;k<Stand.size();++k)
        {
            const auto& r=Stand[k];
            const auto id=r.Tree.Id;
            const unsigned cell=Grid(id);
            if (cell>=index.size() || index[cell]) return false;
            index[cell]=k+1;
            if (!r.Slope) continue;
            if (r.Original || r.Tree.Form!=101) return false;
            // Full ordering by immutable cell. Placement order is unchanged.
            ranked.push_back((std::uint64_t(Coast::Scramble(seed^cell))<<32)|cell);
        }
        std::sort(ranked.begin(),ranked.end());
        for (auto rank:ranked)
        {
            const unsigned cell=unsigned(rank);
            auto& r=Stand[index[cell]-1];
            auto& p=r.Tree;
            const auto s=w.At(p.X,p.Y);
            if (!s) return false;
            const auto form=Choose<Independent>(w,*s,r,seed);
            if (form==101) continue;
            const auto& a=*TreeArt::Find(form);
            const auto& base=*TreeArt::Find(101);
            if (a.RootM>base.RootM || a.TrunkRadiusM!=base.TrunkRadiusM ||
                a.TrunkHeightM!=base.TrunkHeightM || a.Intent!=base.Intent ||
                p.Scale<a.MinScale || p.Scale>a.MaxScale || a.ClearanceM<base.ClearanceM ||
                !clear(p.X,p.Y,p.Scale*a.RootM)) return false;
            if (!Fits(index,cell,p,a)) {++Tally.WiderVeto;continue;}
            p.Form=form;
            if (form==102) ++Tally.Gale;
            if (form==202) ++Tally.Vault;
            if (form==203) ++Tally.Reach;
            if (form==302) ++Tally.Lantern;
        }
        Complete=true;
        return true;
    }

private:
    static constexpr int Side=2*Wildwood::Limit;
    std::vector<Row> Stand;
    Counts Tally{};
    bool Started=false,Complete=false;
    static unsigned Grid(std::uint64_t id)
    {
        return unsigned(((id>>16)&65535u)-1)*Side+unsigned(id&65535u)-1;
    }

    template<bool Independent>
    static unsigned Choose(const World& w,const Site& s,const Row& row,unsigned seed)
    {
        using Coast::Ramp;
        const auto& p=row.Tree;
        const auto h=Belt::Habitat<Independent>(w,p.X,p.Y,s);
        const int i=int(p.Id&65535u),j=int((p.Id>>16)&65535u);
        const auto draw=[&](int k){return Coast::Unit(seed,i,j,24740+k);};
        const double soil=Ramp(.24,.67,s.Soil)*(1.-Ramp(.31,.62,s.Bedrock));
        const double moist=Ramp(.19,.38,s.Moisture)*(1.-Ramp(.67,.89,s.Moisture));
        const double mild=1.-Ramp(37.,76.,p.Z);
        const double age=row.Growth.Maturity;
        const auto field=Independent ? Lineage::EcologyField(w) : w.Field;
        const double lineage=field.Noise(p.X+8.*h.Pioneer,p.Y,27.,24758);
        const double stand=.19*lineage+.13*(age-.45);
        const bool corrie=w.Producer==0x54530110u,ridge=w.Producer==0x54530116u;
        const double deposit=Ramp(.035,.18,s.SedimentM);
        const double nursery=soil*(.16+.84*moist)*(.35+.65*mild);
        // Maple occupies long undisturbed, warmer shoulders. Early birch
        // tracks drainage, mineral benches and openings below shelter.
        const double maple=Unit(.21+.53*moist+.53*age+.25*h.Shelter-
                                .59*h.Pioneer-.29*deposit+.36*lineage);
        const double grove=corrie ? .33+.43*h.Shelter+.42*h.Wet+.15*deposit :
                           ridge ? .06+.43*deposit+.19*h.Wet-.32*s.Exposure :
                           .58+.31*h.Shelter+.12*h.Grove;
        if (draw(0)<nursery*Unit(grove+stand))
        {
            const double hardwood=corrie ? .21*maple : ridge ? .12*maple : maple;
            if (draw(1)>=hardwood) return 302;
            return draw(2)<.17+.58*h.Pioneer+.12*lineage ? 203 : 202;
        }
        // Mature windswept leaders break up exposed spruce cohorts.
        const double exposure=Ramp(.16,.51,s.Exposure);
        const double wind=ridge ? .35+.52*exposure+.22*age :
                          corrie ? .08+.35*exposure+.13*age : .08+.26*exposure+.10*age;
        return draw(3)<Unit(wind-.19*lineage) ? 102 : 101;
    }

    bool Fits(const std::vector<unsigned>& index,unsigned cell,const Stem& p,const TreeArt::Profile& a) const
    {
        // Test the wider profile against ALL retained rows, including
        // previous conversions, existing older trees and saplings. The
        // greatest possible threshold is 2*.46*4.40*1.06 < 6.4064 m.
        const int i=int(cell%Side),j=int(cell/Side);
        for (int v=std::max(0,j-2);v<=std::min(Side-1,j+2);++v)
        for (int u=std::max(0,i-2);u<=std::min(Side-1,i+2);++u)
        {
            const unsigned at=index[v*Side+u];
            if (!at || (v==j && u==i)) continue;
            const auto& q=Stand[at-1].Tree;
            const auto& b=*TreeArt::Find(q.Form);
            const double gap=(b.Intent==TreeArt::Collision::ExistingProxy ? .46 : .36)*
                             (p.Scale*a.CrownM+q.Scale*b.CrownM);
            if ((p.X-q.X)*(p.X-q.X)+(p.Y-q.Y)*(p.Y-q.Y)<gap*gap) return false;
        }
        return true;
    }
};
}
