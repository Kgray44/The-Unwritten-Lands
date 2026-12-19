// Reconcile a one-fern mismatch in 118-CorrieWalkBeltC against the
// accepted ID list. No world changes. Same inputs as BeltFloor.cpp.
#include <memory>
#include <fstream>
#include <string>
#include <set>
#include "InitialFloor.h"
#include "Verdant/Journey.h"
#include "Verdant/Biosphere/Belt.h"
#include "Verdant/Biosphere/Brakes.h"

namespace
{
namespace Route=Verdant::CoveSelection;
#include "Probe.inl"
#include "StandView.inl"

void Corrie(const W::World& w,WoodlandFixture& s)
{
    W::Belt plan;
    auto clear=[&](double x,double y,double r){return s.Clear(x,y,r);};
    assert(plan.Build(w,.64f,clear,true));
    s.Parents.clear();
    s.Identity=14695981039346656037ull;
    for (const auto& r:plan.Rows())
    {
        const auto& p=r.Tree;
        s.Parents.push_back(p);
        const auto* crown=Art::CrownFor(p.Form,p.Id);
        s.Identity=((s.Identity^p.Id)*1099511628211ull^(p.Form*4+(crown ? crown->Slot : 0u)))*1099511628211ull;
    }
    assert(s.Identity==0x152a9ba990d7c5c1ull);
}

void Inspect(const InitialFloor& s,const W::World& w,const W::Canopy& c,std::span<const W::Bud> rows,
             const W::Bud& b)
{
    std::printf("source=%llu candidate=%llu code=%u x=%.15f y=%.15f size=%.4f radius=%.8f\n",
                b.Parent,b.Id,b.Code,b.X,b.Y,b.Size,b.RadiusM);
    const auto f=c.At(w,b.X,b.Y).value();
    const auto site=w.At(b.X,b.Y).value();
    std::printf("shade=%.10f sun=%.10f soil=%.10f moisture=%.10f normal=%.10f\n",
                f.Shade,f.Sun,site.Soil,site.Moisture,site.NormalZ);
    auto distance=[&](double x,double y,double r){
        return std::hypot(x-b.X,y-b.Y)-b.RadiusM-.025-r;
    };
    double prior=100.,root=100.,held=100.;
    for (const auto& d:s.Prior)
    {
        const auto delta=distance(d.X,d.Y,d.R);
        prior=std::min(prior,delta);
        if (delta<.35)
            std::printf("prior x=%.12f y=%.12f r=%.12f d=%.12f\n",d.X,d.Y,d.R,delta);
    }
    for (const auto& p:s.Roots117)
        if (distance(p.X,p.Y,0.)<3.)
            std::printf("original IJK=%d,%d,%d xy=%.12f,%.12f kind=%u\n",p.I,p.J,p.K,p.X,p.Y,unsigned(p.Kind));
    for (const auto& p:s.Parents)
    {
        const double r=std::max(.32,Art::Find(p.Form)->RootM*p.Scale);
        root=std::min(root,distance(p.X,p.Y,r));
        if (p.Id==b.Parent) std::printf("parent %.16f %.16f %.16f form=%u\n",p.X,p.Y,p.Scale,p.Form);
    }
    for (const auto& q:rows)
    {
        if (q.Id==b.Id) break;
        held=std::min(held,distance(q.X,q.Y,q.RadiusM+.025));
    }
    std::printf("gap prior=%.15f root=%.15f earlier=%.15f\n",prior,root,held);
}
}

int main()
{
    const auto w=Route::ForestFor({232,512.,84.},Route::Corrie.Digest);
    auto floor=std::make_unique<InitialFloor>(w,true,nullptr,Corrie);
    const auto& s=*floor;
    W::Canopy c;
    for (const auto& t:s.Parents) assert(c.Add(t));
    assert(c.Freeze(w));
    W::Regeneration plan;
    assert(plan.Begin(c,w,128,s.Prior.size()));
    for (const auto& d:s.Prior) assert(plan.Keep(d.X,d.Y,d.R));
    while (!plan.Ready()) assert(plan.Step(c,w,128,16));
    const auto rows=plan.Resolve(c,w,128).value();
    std::map<unsigned,unsigned> counts;
    std::vector<const W::Bud*> kept;
    Receipt receipt;
    for (const auto& b:rows) if (Fit(s,w,b)==Keep)
    {
        ++counts[b.Code];
        kept.push_back(&b);
        receipt.Add(b);
    }
    for (auto [form,n]:counts) std::printf("%u=%u ",form,n);
    std::printf("proposed=%zu accepted=%u ids=%016llx\n",rows.size(),receipt.Count,receipt.Hash);
    assert(receipt.Count==25197 && receipt.Hash==0x2f701fae4083b21dull);
    // Native log has exactly 6,347 CopperCurl and 392 ForkedFan. Replay
    // the usual order after omitting each surplus record in turn.
    unsigned matches=0;
    Receipt prefix;
    for (std::size_t k=0;k<kept.size();++k)
    {
        const auto& b=*kept[k];
        if ((b.Code==503 && counts[503]>6347) || (b.Code==504 && counts[504]>392))
        {
            Receipt trial=prefix;
            for (std::size_t n=k+1;n<kept.size();++n) trial.Add(*kept[n]);
            if (trial.Count==25196 && trial.Hash==0x05452df934396486ull)
            {
                Inspect(s,w,c,rows,b);
                ++matches;
            }
        }
        prefix.Add(b);
    }
    std::printf("matches=%u\n",matches);
    return matches==1 ? 0 : 1;
}
