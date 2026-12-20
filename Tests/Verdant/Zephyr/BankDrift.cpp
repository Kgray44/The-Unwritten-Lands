// Signed stream transport, finite-depth retention and release through the
// shared Pool. Isolated contacts only. No level or real tree is admitted.
#include "Verdant/Zephyr/Underlight.h"
#include <cassert>
#include <cstdio>
#include <limits>
#ifdef NDEBUG
#error Keep assertions
#endif
namespace Z=Verdant::Zephyr;
namespace W=Z::Wrack;
using Z::V;

int main()
{
    Z::Surface water{0.,{0.,0.,1.},{.4,.3,0.},true,0.,0.,true,.04,true};
    assert(W::CanSupply(water));
    for (int i=0;i<7;++i)
    {
        auto bad=water;
        const auto invalid=std::numeric_limits<double>::quiet_NaN();
        if (i==0) bad.Depth=.039;
        if (i==1) bad.Creek=false;
        if (i==2) bad.Current={};
        if (i==3) bad.Height=invalid;
        if (i==4) bad.Depth=invalid;
        if (i==5) bad.Current.Y=invalid;
        if (i==6) bad.Current.Z=invalid;
        assert(!W::CanSupply(bad));
    }
    const Verdant::Biosphere::Woodland::Canopy empty;
    unsigned cases=0;
    for (int i=0;i<16;++i)
    {
        const double a=i*Z::Tau/16.;
        const V axis{std::cos(a),std::sin(a),0.},side{-axis.Y,axis.X,0.};
        W::Reach reach{{},axis,side};
        const V bank=reach.Focus();
        const auto allowed=[&](V p){return reach(Verdant::Wildwood::Stem{1,202,p.X,p.Y,p.Z,1.,0.});};
        assert(allowed(bank) && !allowed(bank+axis*5.) && !allowed(bank-side*6.) &&
               !allowed(bank+side*5.) && !allowed(bank-axis*7.));
        for (const auto kind:{Z::Kind::Maple,Z::Kind::Birch,Z::Kind::Needle,Z::Kind::Samara,Z::Kind::Twig})
        for (int hz:{24,60,120})
        {
            const double low=kind==Z::Kind::Twig ? .0049 : .00245;
            Z::Pool pool{};
            pool.Delay=10.; // existing item only
            Z::Flake leaf{};
            leaf.Type=kind;leaf.Parent=17;leaf.ArrivedByWater=true;
            leaf.State=Z::Phase::Float;leaf.Life=8.;leaf.Tint=.5;
            assert(pool.Admit(leaf));
            auto& f=pool.Slots[0];
            int pins=0,lifts=0;
            for (int tick=0;tick<3*hz;++tick)
            {
                // Same blue-channel rounding used by BedAt. Shallow
                // fluctuations precede the wet pulse and a reverse current.
                const double wet=tick<hz ? (tick%2?.30:0.) : 1.;
                const double depth=low+wet*.03*std::round(low/.11*255.)/255.;
                const auto speed=tick<2*hz ? .48 : -.31;
                auto hit=water;
                hit.BedNormal=V{-.12,.07,1.}.Unit();
                hit.Depth=depth;hit.Height=depth-low;hit.Current=axis*speed;
                auto before=f.State;
                const auto check=pool.Advance(empty,{},V{0.,0.,1.},{{8.,0.,0.},1.},1./hz,
                    [&](V){return std::optional{hit};},&Z::Move,&W::Settle);
                assert(check.Alive==1 && check.Queries==1 && !check.Reads && !check.Emitted);
                assert(f.Parent==17 && f.Cling>0. && !f.Lifted);
                pins+=int(before==Z::Phase::Float && f.State==Z::Phase::Rest);
                lifts+=int(before==Z::Phase::Rest && f.State==Z::Phase::Float);
                if (tick<hz)
                {
                    assert(std::abs(f.P.Z+low-.0025)<1.e-12 && (f.Up-hit.BedNormal).Squared()<1.e-15);
                    pool.Brush(f.P,axis,.95);
                    assert(f.State==Z::Phase::Rest && f.P.X==0. && f.P.Y==0.);
                    assert(!pool.Plant(f.P,axis,6.,0.,0.).Leaves);
                }
                else assert(f.State==Z::Phase::Float && (f.Velocity-hit.Current).Squared()<1.e-15 &&
                            (f.Up-hit.Normal).Squared()<1.e-15 && std::abs(f.P.Z-hit.Height-.005)<1.e-12);
            }
            assert(pins==1 && lifts==1);
            // Move uses the preceding sample. The last negative step is pending.
            assert(std::abs(f.P.X*axis.X+f.P.Y*axis.Y-(.17+.31/hz))<1.e-8);
            auto stock=water;
            stock.Depth=low;stock.WoodedBank=false;
            W::Settle(f,stock);
            assert(f.State==Z::Phase::Float);
            stock.WoodedBank=true;stock.Creek=false;
            W::Settle(f,stock);
            assert(f.State==Z::Phase::Float);
            stock.Creek=true;stock.Depth=0.;
            W::Settle(f,stock);
            assert(!f.Active());
            ++cases;
        }
    }
    std::printf("PASS %u parented strand, runoff and reverse-current cases\n",cases);
}
