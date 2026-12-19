// Isolated pressure and anchor test only. See LineageOverlay.py.
// Never mix this executable with existing worlds, placements or saves.
#include <memory>
#include <fstream>
#include <iomanip>
#include <string>
#include <set>
#include "WoodlandFixture.h"
#include "Verdant/Journey.h"
#ifdef BIOSPHERE_OLDGROWTH
#include "Verdant/Terra/Woodland.h"
#include "Verdant/Arbor/OldGrowth.h"
#ifdef BIOSPHERE_DOMINANTS
#include "Verdant/Arbor/Dominants.h"
#endif
#endif
namespace Verdant::Biosphere::Lineage
{
inline unsigned FixtureCount=0;
}
#include "Verdant/Biosphere/BeltMix.h"
namespace L=Verdant::Biosphere::Lineage;

int main()
{
    namespace Route=Verdant::CoveSelection;
    const auto w=Route::ForestFor({204,512.,84.},Route::Ridge.Digest);
    assert(L::Eligible(w) && w.Field.Seed==204);
    assert(L::EcologyField(w).Seed==0x3bfb9950u);
    // Same address, separate sampling domain on the new world. This is
    // the original 876182438071 control cell, never a placement target.
    const auto witness=Verdant::Wildwood::Scatter(L::EcologyField(w).Seed,28,-16);
    assert(std::abs(witness.X-88.5790742014885)<.000001 &&
           std::abs(witness.Y+47.754835631275185)<.000001);
    const auto fixture=std::make_unique<WoodlandFixture>(w);
    // Derive the original-row quota independently from the matching
    // fixture. The 1,446 legacy admission is left untouched.
    L::FixtureCount=unsigned(fixture->Parents.size());
    auto clear=[&](double x,double y,double r){return fixture->Clear(x,y,r);};
    auto start=Clock::now();
    W::BeltMix plan;
    assert(plan.Build(w,.64f,clear,true));
    const auto ms=Milliseconds(start);
    W::Canopy canopy;
    W::Canopy wrong;
    std::ofstream out("RidgeLineage.csv");
    out<<"Id,Form,X,Y,Z,Scale,Yaw,Original,Slope,HeightGrade,Exposure,Maturity,Crown,Root,Body,Moisture,ChannelM,Soil\n"
       <<std::setprecision(17);
    double approach=1.e3,resume=1.e3,arrival=1.e3;
    std::uint64_t sig=14695981039346656037ull;
    unsigned bodies=0;
    assert(plan.Stats().Original==fixture->Parents.size());
    std::size_t prefix=0;
    for (const auto& r:plan.Rows())
    {
        const auto& p=r.Tree;
        assert(canopy.Add(p));
        const auto i=int(p.Id&65535u)-155,j=int((p.Id>>16)&65535u)-155;
        auto legacy=Verdant::Wildwood::Scatter(w.Field.Seed,i,j);
        if (prefix==0 && r.Original)
        {
            auto bad=p;
            bad.X=legacy.X;bad.Y=legacy.Y;
            bad.Z=w.At(bad.X,bad.Y)->ElevationM;
            assert(wrong.Add(bad));
        }
        if (r.Original)
        {
            const auto& a=fixture->Parents.at(prefix++);
            assert(a.Id==p.Id && a.X==p.X && a.Y==p.Y && a.Form==p.Form);
        }
        const auto& a=*Art::Find(p.Form);
        const double radius=(r.Slope ? 1.15 : a.RootM)*p.Scale+L::GuardM;
        const auto site=w.At(p.X,p.Y).value();
        assert((p.Id>>32)==204 && clear(p.X,p.Y,radius));
        const bool crossing=p.X> -radius && p.X<68.+radius;
        arrival=std::min(arrival,std::hypot(p.X,p.Y)-radius-6.71);
        if (crossing) approach=std::min(approach,std::abs(p.Y)-radius-3.55);
        resume=std::min(resume,std::hypot(p.X-std::clamp(p.X,47.718,56.558),p.Y-3.463)-radius-.44);
        assert(p.X<=43.-radius || p.X>=61.+radius || p.Y<=-radius || p.Y>=7.+radius);
        const bool physical=a.Intent==Art::Collision::ExistingProxy;
        bodies+=physical;
        sig=((sig^p.Id)*1099511628211ull^p.Form)*1099511628211ull;
        out<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Scale<<','<<p.Yaw<<','
           <<r.Original<<','<<r.Slope<<','<<std::tan(site.SlopeRad)<<','<<r.Growth.Exposure<<','<<r.Growth.Maturity
           <<','<<a.CrownM*p.Scale<<','<<a.RootM*p.Scale<<','<<physical<<','<<site.Moisture<<','<<site.ChannelM<<','<<site.Soil<<'\n';
    }
    assert(prefix==L::FixtureCount && out && canopy.Freeze(w) && !wrong.Freeze(w));
    std::printf("lineage domain=%08x originals=%u trees=%zu physical=%u codes=%016llx canopy=%016llx "
        "arrival=%.4f approach=%.4f resume=%.4f ms=%.3f\n",L::EcologyField(w).Seed,L::FixtureCount,
        plan.Rows().size(),bodies,sig,canopy.Snapshot(),arrival,approach,resume,ms);
#ifdef BIOSPHERE_OLDGROWTH
    #include "Landmark.inl"
#endif
    assert(arrival>=0. && resume>=0. && approach>=0.);
}
