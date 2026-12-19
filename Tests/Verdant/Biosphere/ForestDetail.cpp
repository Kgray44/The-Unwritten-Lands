#include "InitialFloor.h"
#include "Verdant/Biosphere/ForestDetail.h"
#include <memory>
#include <set>

namespace
{
using Rows=std::vector<W::Bud>;

Rows Trial(const InitialFloor& s,unsigned budget)
{
    const auto& w=*s.Land.Source;
    auto trees=s.Parents;
    auto kept=s.Prior;
    if (budget==1)
    {
        std::shuffle(trees.begin(),trees.end(),std::mt19937(11));
        std::shuffle(kept.begin(),kept.end(),std::mt19937(42));
    }
    W::Canopy c;
    W::Regeneration prior;
    W::Thicket brush;
    for (const auto& t:trees) assert(c.Add(t));
    assert(c.Freeze(w) && prior.Begin(c,w,52,kept.size()));
    for (const auto& p:kept) assert(prior.Keep(p.X,p.Y,p.R));
    while (!prior.Ready()) assert(prior.Step(c,w,52,budget));
    assert(brush.Begin(c,w,52,prior));
    while (!brush.Ready()) assert(brush.Step(c,w,52,prior,budget));
    const auto first=*prior.Resolve(c,w,52);
    const auto second=*brush.Resolve(c,w,52,prior);
    const Rows old(first.begin(),first.end()),shrubs(second.begin(),second.end());
    const auto fits=[&](const W::Bud& b){
        const double z=s.Ground(b.X,b.Y);
        return s.Clear(b.X,b.Y,b.RadiusM) && !s.Floodplain(b.X,b.Y,z) &&
               z>1.2+b.MaxGrade*b.SupportM*1.415+b.ReliefM && W::DryContact(w,b,z,true).has_value();
    };
    std::set<std::uint64_t> deposits;
    for (const auto& b:first)
        if (Verdant::Arbor::Litter::Find(b.Code) && fits(b)) deposits.insert(b.Id);

    const auto run=[&](std::uint64_t cut,std::uint64_t veto,int mode){
        W::ForestDetail d;
        const auto accepted=[&](const W::Bud& b)->std::optional<bool>{
            if (mode==1) return {};
            return mode!=3 && b.Id!=cut && deposits.contains(b.Id);
        };
        const auto clear=[&](const W::Bud& b)->std::optional<bool>{
            if (mode==2) return {};
            return b.Id!=veto && fits(b);
        };
        const auto start=Clock::now();
        assert(d.Begin(c,w,52,prior,brush) && !d.Resolve(c,w,52,prior,brush));
        double peak=0.;
        while (!d.Ready())
        {
            const auto t=Clock::now();
            if (!d.Step(c,w,52,prior,brush,budget,accepted,clear))
            {
                assert((mode==1 || mode==2) && !d.Resolve(c,w,52,prior,brush));
                return Rows{};
            }
            peak=std::max(peak,Milliseconds(t));
        }
        assert(mode!=1 && mode!=2);
        const auto got=d.Resolve(c,w,52,prior,brush);
        assert(got && !d.Resolve(c,w,53,prior,brush) && !d.Resolve(c,w,52,prior,W::Thicket{}));
        if (!cut && !veto && mode==0 && budget>1)
            std::printf("pockets work=%.4f peak=%.4f bytes=%zu\n",Milliseconds(start),peak,d.Bytes());
        return Rows(got->begin(),got->end());
    };
    const Rows rows=run(0,0,0);
    assert(!rows.empty() && rows.size()<=6*c.Count());
    if (budget==1) return rows;
    assert(run(0,0,1).empty() && run(0,0,2).empty() && run(0,0,3).empty());
    auto expected=rows;
    const auto cut=rows.front().Parent,veto=rows.back().Id;
    std::erase_if(expected,[&](const W::Bud& b){return b.Parent==cut || b.Id==veto;});
    assert(expected==run(cut,veto,0));
    assert(std::ranges::equal(old,*prior.Resolve(c,w,52)) && std::ranges::equal(shrubs,*brush.Resolve(c,w,52,prior)));

    for (const auto& t:trees) kept.push_back({t.X,t.Y,std::max(.32,Art::Find(t.Form)->RootM*t.Scale)});
    for (const auto& b:old) kept.push_back({b.X,b.Y,b.RadiusM+.025});
    for (const auto& b:shrubs) kept.push_back({b.X,b.Y,b.RadiusM+.075});
    std::set<std::uint64_t> ids,anchors;
    int count[4]={},seams=0,wet[2]={};
    double moisture[2]={},shade[2]={},route=1.e6;
    std::uint64_t hash=14695981039346656037ull;
    for (const auto& b:rows)
    {
        const auto* form=Verdant::Arbor::WoodlandDetail::Find(b.Code);
        assert(form && b.StemClass==0 && deposits.contains(b.Parent) && ids.insert(b.Id).second && fits(b));
        assert((b.Id&3)<3 && ((b.Id>>2)&0x3fffff)==(b.Parent&0x3fffff));
        assert(b.RadiusM==form->TiltedRadiusM*b.Size && b.SupportM==form->RootM*b.Size);
        for (const auto& p:kept)
        {
            if (std::abs(b.X-p.X)>4. || std::abs(b.Y-p.Y)>4.) continue;
            assert(std::hypot(b.X-p.X,b.Y-p.Y)>=p.R+b.RadiusM+W::ForestDetail::Gap-1.e-9);
        }
        kept.push_back({b.X,b.Y,b.RadiusM});
        anchors.insert(b.Parent);
        hash=((hash^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
        const int k=b.Code>436;
        ++count[b.Code-435];
        ++wet[k];
        moisture[k]+=w.At(b.X,b.Y)->Moisture;
        shade[k]+=c.At(w,b.X,b.Y)->Shade;
        route=std::min(route,std::hypot(b.X-std::clamp(b.X,0.,68.),b.Y)-b.RadiusM);
        seams+=std::floor(b.X/12.)!=std::floor((b.X+b.RadiusM)/12.) ||
               std::floor((b.X-b.RadiusM)/12.)!=std::floor(b.X/12.) ||
               std::floor((b.Y-b.RadiusM)/12.)!=std::floor((b.Y+b.RadiusM)/12.);
    }
    std::printf("detail %zu anchors=%zu 435-438=%d/%d/%d/%d seams=%d route=%.3f hash=%016llx\n",
        rows.size(),anchors.size(),count[0],count[1],count[2],count[3],seams,route,hash);
    assert(route>3.55 && wet[0] && wet[1] && anchors.size()<rows.size());
    std::printf("moisture=%.3f/%.3f shade=%.3f/%.3f\n",moisture[0]/wet[0],moisture[1]/wet[1],
        shade[0]/wet[0],shade[1]/wet[1]);
    assert(moisture[0]/wet[0]>moisture[1]/wet[1] && shade[0]/wet[0]>shade[1]/wet[1]);
    return rows;
}

void Check(const W::World& w)
{
    const auto s=std::make_unique<InitialFloor>(w,true);
    const auto ordered=Trial(*s,16);
    assert(ordered==Trial(*s,1));
}
}

int main()
{
    Check(V::Drumlins::Generate({204,512.,84.}));
    Check(V::Corries::Generate({232,512.,84.}));
    for (unsigned seed:{204u,232u}) Check(V::Seepage::Generate({seed,512.,84.}));
}
