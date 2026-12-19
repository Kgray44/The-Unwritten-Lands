// Portable probe. Ordinary -> independent -> ordinary on one field.
// Run in a scratch directory. Its output is never a live world grant.
// Never use the older generated overlay or a substituted original-row quota.
#include "WoodlandFixture.h"
#include "Verdant/Biosphere/BeltMix.h"
#include "Verdant/Biosphere/RidgeCoverage.h"
#include <fstream>
#include <iomanip>
#include <memory>

namespace L=Verdant::Biosphere::Lineage;
namespace Route=Verdant::CoveSelection;
namespace Forest=Verdant::Wildwood;

static_assert(Route::ForestMark(3,2,8,204,Route::Ridge.Digest));
static_assert(!Route::ForestMark(L::ReviewSchema,2,8,204,Route::Ridge.Digest));
static_assert(!Route::ForestMark(L::ReviewSchema,0,8,204,Route::Ridge.Digest));

template<bool Fresh>
static L::Receipt Run(const W::World& w,const WoodlandFixture& fixture,const char* file=nullptr)
{
    const auto clear=[&](double x,double y,double r){return fixture.Clear(x,y,r);};
    const auto start=Clock::now();
    W::BeltMix plan;
    assert(plan.Build<Fresh>(w,.64f,clear,true));
    const double ms=Milliseconds(start);
    const auto& n=plan.Stats();
    assert(plan.Rows().size()==n.Original+n.Added);
    assert(plan.Rows().size()<=W::BeltMix::MaxRows);

    // Independent walk in the opposite order, before gap filling. These
    // are the actual original Grow winners, not the ordinary 1,446 rows.
    std::vector<Forest::Stem> winners;
    if constexpr (Fresh)
    {
        for (int j=Forest::Limit-1;j>=-Forest::Limit;--j)
        for (int i=Forest::Limit-1;i>=-Forest::Limit;--i)
            if (const auto stem=Forest::Grow<true>(w,i,j,.64f,clear)) winners.push_back(*stem);
        std::reverse(winners.begin(),winners.end());
    }
    else winners=fixture.Parents;
    assert(n.Original==winners.size() && !winners.empty());
    W::Canopy canopy,wrong;
    assert(wrong.Add(winners.front()) && !wrong.Freeze<!Fresh>(w));
    std::ofstream out;
    if (file)
    {
        out.open(file);
        out<<"Id,Form,X,Y,Z,Scale,Yaw,Original,Slope,HeightGrade,Exposure,Maturity,Crown,Root,Body,Moisture,ChannelM,Soil\n"
           <<std::setprecision(17);
    }
    unsigned original=0,slopes=0,bodies=0;
    double approach=1.e3,resume=1.e3,arrival=1.e3;
    std::uint64_t display=14695981039346656037ull,previous=0;
    for (const auto& r:plan.Rows())
    {
        const auto& p=r.Tree;
        assert(previous<p.Id && (p.Id>>32)==204 && canopy.Add(p));
        previous=p.Id;
        if (r.Original)
        {
            const auto& src=winners.at(original++);
            assert(!r.Slope && p.Id==src.Id && p.Form==src.Form && p.X==src.X &&
                p.Y==src.Y && p.Z==src.Z && p.Scale==src.Scale && p.Yaw==src.Yaw);
        }
        const auto& a=*Art::Find(p.Form);
        const bool physical=a.Intent==Art::Collision::ExistingProxy;
        bodies+=unsigned(physical);
        slopes+=unsigned(r.Slope);
        const auto* crown=Art::CrownFor(p.Form,p.Id);
        const auto key=p.Form*4u+(crown ? crown->Slot : 0u);
        display=((display^p.Id)*1099511628211ull^key)*1099511628211ull;
        if constexpr (Fresh)
        {
            // Conversions still inherit the larger 101 support test.
            const double radius=(r.Slope ? 1.15 : a.RootM)*p.Scale+L::GuardM;
            assert(clear(p.X,p.Y,radius));
            arrival=std::min(arrival,std::hypot(p.X,p.Y)-radius-6.71);
            if (p.X> -radius && p.X<68.+radius)
                approach=std::min(approach,std::abs(p.Y)-radius-3.55);
            resume=std::min(resume,std::hypot(p.X-std::clamp(p.X,47.718,56.558),p.Y-3.463)-radius-.44);
            assert(p.X<=43.-radius || p.X>=61.+radius || p.Y<=-radius || p.Y>=7.+radius);
        }
        if (file)
        {
            const auto site=w.At(p.X,p.Y).value();
            out<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Scale<<','<<p.Yaw<<','
               <<r.Original<<','<<r.Slope<<','<<std::tan(site.SlopeRad)<<','<<r.Growth.Exposure<<','<<r.Growth.Maturity
               <<','<<a.CrownM*p.Scale<<','<<a.RootM*p.Scale<<','<<physical<<','<<site.Moisture<<','<<site.ChannelM<<','<<site.Soil<<'\n';
        }
    }
    assert(original==n.Original && bodies==n.Physical && slopes==n.Slopes);
    assert(canopy.Freeze<Fresh>(w) && canopy.Current(w));
    L::Receipt packet{original,unsigned(plan.Rows().size()),bodies,slopes,display,canopy.Snapshot()};
    std::printf("fresh=%d original=%u total=%u physical=%u slopes=%u display=%016llx canopy=%016llx build_ms=%.3f\n",
        int(Fresh),original,packet.Total,bodies,slopes,packet.Display,packet.Canopy,ms);
    if (file)
    {
        out.close();
        assert(out);
        L::Coverage coverage;
        assert(coverage.Measure(w,canopy));
        auto band=[file](const char* name,const L::Band& b)
        {
            std::printf("%s %s sites=%u bare=%u sheltered=%u mean=%.6f\n",file,name,b.Sites,b.Bare,b.Sheltered,b.Mean());
        };
        band("approach",coverage.Approach);
        band("shoulders",coverage.Shoulders);
        band("steep",coverage.Steep);
    }
    if constexpr (Fresh)
    {
        std::printf("domain=%08x arrival=%.5f approach=%.5f resume=%.5f\n",
            L::EcologyField(w).Seed,arrival,approach,resume);
        assert(arrival>=0. && approach>=0. && resume>=0.);
    }
    return packet;
}

int main()
{
    const auto w=Route::ForestFor({204,512.,84.},Route::Ridge.Digest);
    assert(L::Eligible(w) && L::EcologyField(w).Seed==0x3bfb9950u);
    const auto fixture=std::make_unique<WoodlandFixture>(w);
    const auto prior=Run<false>(w,*fixture,"RidgeMixed.csv");
    assert(prior.Original==1446 && prior.Total==8094 && prior.Physical==7701 &&
           prior.Slopes==5634 && prior.Display==0x0e1d287073a85e52ull);
#ifndef BIOSPHERE_FAST_STUDY
    assert(prior.Canopy==0xe9206c1404374d35ull);
#endif
    const auto fresh=Run<true>(w,*fixture,"RidgeLineage.csv");
    L::Receipt probe;
    L::Coverage measured;
    assert(L::Rehearse(w,.64f,[&](double x,double y,double r){return fixture->Clear(x,y,r);},probe,measured));
    assert(probe==fresh && !L::Authorizes(probe));
    assert(fresh.Display!=prior.Display && fresh.Canopy!=prior.Canopy && !L::Authorizes(prior));
    assert(!L::Authorizes({}));
    auto stale=fresh;
    stale.Display=prior.Display;
    assert(!L::Authorizes(stale));
    stale=fresh;
    stale.Canopy=prior.Canopy;
    assert(!L::Authorizes(stale));
    assert(Run<false>(w,*fixture)==prior);
    const auto wild=Route::ForestFor({204,512.,84.},Route::Wildwood.Digest);
    assert(!L::Eligible(wild));
    const auto stock=Run<false>(wild,*std::make_unique<WoodlandFixture>(wild),"WildwoodMixed.csv");
    assert(stock.Total==8922 && stock.Display==0x2f28620e5b94821dull && stock.Canopy==0x7a44f0a524e30890ull);
}
