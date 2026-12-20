// Real crown points and pool, prescribed stream plane. No world grant.
#include "Verdant/Zephyr/WaterLanding.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Keep assertions
#endif

namespace Z=Verdant::Zephyr;
namespace W=Z::WaterLanding;
using Z::V;
int main()
{
    const Verdant::Biosphere::Woodland::Canopy empty;
    unsigned cases=0,edge=0;
    double peak=0.;
    for (const unsigned form:{202u,302u})
    for (const int hz:{24,30,60,90,120})
    for (unsigned seed=0;seed<24;++seed)
    {
        const auto& forms=Verdant::Arbor::ShedPoints::Forms;
        std::uint8_t profile=0;
        const std::string_view mesh=form==202 ? "SM_Folia_Bower" : "SM_Folia_Lantern";
        while (profile<std::size(forms) && forms[profile].Mesh!=mesh) ++profile;
        const Z::Branch b{{876182634654ull,form,1.,-2.,0.,.98,15.*seed},profile,93};
        assert(b.Matched());
        unsigned key=seed*709;
        auto leaf=Z::FromCrown(b,key);
        assert(leaf.Active());
        while (leaf.Type==Z::Kind::Samara) leaf=Z::FromCrown(b,++key);
        assert(W::Natural(leaf) && leaf.CrownRow==93 && leaf.CrownSeat==Z::SeatIndex(key)+1);
        assert((leaf.P-Z::RestPoint(b.Tree,forms[profile].Seats[leaf.CrownSeat-1])).Squared()<1.e-18);
        assert(!W::Natural(Z::Shed(b,key)));
        Z::Pool pool{};
        pool.Delay=30.;
        assert(pool.Admit(leaf));
        auto& f=pool.Slots[0];
        const auto up=V{.07*(int(seed%5)-2),.08*(int(seed%3)-1),1.}.Unit();
        Z::Surface water{0.,up,{.4,-.27,0.},true,0.,0.,true,.20,true};
        const auto plane=[&](V p){return -(p.X*up.X+p.Y*up.Y)/up.Z;};
        int touched=-1;
        for (int tick=0;tick<9*hz;++tick)
        {
            const auto before=f;
            const auto stats=pool.Advance(empty,{},V{0.,0.,2.},{{.26,-.13,0.},.4},1./hz,
                [&](V p){water.Height=plane(p);return std::optional{water};},&Z::Move,&W::Settle);
            assert(stats.Queries==1 && stats.Alive==1 && !stats.Emitted);
            if (f.State==Z::Phase::Air)
            {
                assert(touched==-1 && !f.WetFold);
                const auto fan=W::Draw(f,1.);
                assert((f.P.Z-water.Height-.005)*up.Z+W::Low(fan,f.P,up)>-1.e-10);
                continue;
            }
            assert(f.State==Z::Phase::Float && (f.Velocity-water.Current).Squared()==0.);
            const auto fan=W::Draw(f,1.);
            if (touched<0)
            {
                touched=tick;
                assert(f.WetFold && stats.WaterEntries==1 && f.Landed==f.Age);
                auto impact=before;
                Z::Move(impact,{{.26,-.13,0.},.4},1./hz);
                edge+=unsigned(impact.P.Z>water.Height+.005);
                const auto air=Z::Blade(impact,1.);
                const auto snap=Z::Blade(f,1.);
                for (int i=0;i<Z::Stride;++i)
                {
                    assert((air[i].Normal-fan[i].Normal).Squared()<1.e-15);
                    peak=std::max(peak,std::sqrt((air[i].Normal-snap[i].Normal).Squared()));
                }
            }
            else assert(!stats.WaterEntries && std::abs(f.P.X-before.P.X-.4/hz)<1.e-10);
            for (const double scale:{.1,.5,1.})
            {
                const auto drawn=W::Draw(f,scale);
                for (const auto& v:drawn) assert(v.Point.Z-plane(v.Point)>=.005-1.e-10);
            }
            if (!f.WetFold)
            {
                assert(f.Age-f.Landed>=W::Duration);
                const auto flat=Z::Blade(f,1.);
                for (int i=0;i<Z::Stride;++i) assert((flat[i].Point-fan[i].Point).Squared()==0.);
                break;
            }
        }
        assert(touched>=0 && !f.WetFold);
        {
            auto skim=leaf;
            skim.P.Z=water.Height;
            skim.Age=1.;
            W::Settle(skim,water);
            assert(skim.WetFold);
            water.Depth=.003;
            skim.Age+=1./hz;
            W::Settle(skim,water);
            assert(skim.WetFold && skim.State==Z::Phase::Float);
            water.Depth=.002;
            W::Settle(skim,water);
            assert(!skim.WetFold && skim.State==Z::Phase::Rest);
            water.Depth=.20;
        }
        for (int mode=0;mode<9;++mode)
        {
            auto g=leaf;
            auto s=water;
            g.P.Z=s.Height-.01;
            g.Age=1.;
            if (mode==0) g.ArrivedByWater=true;
            if (mode==1) g.Lifted=true;
            if (mode==2) g.CrownSeat=0;
            if (mode==3) s.Depth=.002;
            if (mode==4) s.Water=false;
            if (mode==5) s.Creek=false;
            if (mode==6) s.WoodedBank=false;
            if (mode==7) s.Normal={};
            if (mode==8) g.Landed=.1;
            auto baseline=g;
            Z::Wrack::Settle(baseline,s);
            W::Settle(g,s);
            assert(!g.WetFold && g.State==baseline.State && (g.P-baseline.P).Squared()==0.);
        }
        ++cases;
    }
    assert(edge>0 && peak>1.);
    std::printf("PASS %u falls, %u edge-first, peak stock normal change %.6f\n",cases,edge,peak);
}
