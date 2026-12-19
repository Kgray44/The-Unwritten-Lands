#pragma once
#include <fstream>
#include <iomanip>
// Private 4 m Ridge checks against Core 490d17ed. No detail ticket.
namespace RidgeRoute=Verdant::CoveSelection;
inline void RidgeCheck(const W::World& w,const InitialFloor& s,const W::Canopy& canopy)
{
    assert(w.Valid() && w.Producer==0x54530116u && w.Digest==0xcdc194a5u);
    assert(RidgeRoute::MatchesProducer(w.Field,8,w.Producer,w.Digest));
    assert(!RidgeRoute::MatchesProducer(w.Field,8,0x54530117u,w.Digest));
    assert(!RidgeRoute::MatchesProducer(w.Field,8,V::Drumlins::Producer,w.Digest));
    assert(!RidgeRoute::MatchesProducer(w.Field,7,w.Producer,w.Digest));
    assert(!RidgeRoute::MatchesProducer(w.Field,8,w.Producer,RidgeRoute::Wildwood.Digest));
    assert(!RidgeRoute::MatchesProducer({232,512.,84.},8,w.Producer,w.Digest));
    assert(!RidgeRoute::ForestFor(w.Field,w.Digest^1u).Valid());
    assert(!RidgeRoute::ForestFor({232,512.,84.},w.Digest).Valid());
    assert(!RidgeRoute::ForestFor({204,512.,80.},w.Digest).Valid());
    assert(RidgeRoute::ForSeed(204)==&RidgeRoute::Wildwood);
    assert(RidgeRoute::ForMark(204,w.Digest)==&RidgeRoute::Ridge);
    assert(!RidgeRoute::ForMark(204,0) && !RidgeRoute::ForMark(232,w.Digest));
    const auto old=RidgeRoute::ForestFor(w.Field,RidgeRoute::Wildwood.Digest);
    assert(old.Valid() && old.Producer==V::Drumlins::Producer && !canopy.Current(old));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    assert(!w.TrialFloor);
    constexpr auto expected=0xb9fac58170fe6347ull;
#else
    // Prediction for the matching /fp:fast build, separate from editor.
    constexpr auto expected=0xbd64c81665605191ull;
#endif
    int outside=0,bodies=0;
    std::map<unsigned,int> groups;
    std::array<int,3> split{};
    for (const auto& p:s.Parents)
    {
        const auto* crown=Art::CrownFor(p.Form,p.Id);
        ++groups[p.Form*4+(crown ? crown->Slot : 0u)];
        outside+=p.X<0. || p.X>=144. || std::abs(p.Y)>=48.;
        bodies+=Art::Find(p.Form)->Intent==Art::Collision::ExistingProxy;
        if (p.Form!=101) continue;
        Verdant::Wildwood::DisplayGrowth traits;
        const auto t=Verdant::Wildwood::Grow(w,int(p.Id&65535u)-Verdant::Wildwood::Limit-1,int((p.Id>>16)&65535u)-Verdant::Wildwood::Limit-1,.64f,
            [&](double x,double y,double radius){return s.Clear(x,y,radius);},&traits);
        assert(t && t->Id==p.Id && t->Form==p.Form);
        const auto* mesh=Art::SpireFor(p.Form,p.Id,traits.Exposure,traits.Maturity);
        ++split[mesh?mesh->Slot:0u];
    }
    printf("canopy=%016llx bodies=%d outside=%d split=%d/%d/%d\n",canopy.Snapshot(),bodies,outside,split[0],split[1],split[2]);
    for (auto [code,n]:groups) printf(" %u/%u=%d",code/4,code%4,n);
    printf("\nWhortle=%zu/%zu Moss=%zu Vale=%zu\n",s.Bilberry.size(),s.EarlyBilberry,s.Moss.size(),s.Captured.size());
    std::ofstream dump("trees.csv");
    dump<<std::setprecision(17);
    for (const auto& p:s.Parents) dump<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Yaw<<','<<p.Scale<<'\n';
    assert(dump && canopy.Snapshot()==expected && canopy.Current(w));
    assert(bodies==1366 && outside==1406 && s.Parents.size()==1446 && s.Identity==0x128116e085d8e493ull);
    assert(groups.size()==13 && (split==std::array<int,3>{222,223,226}));
    assert(s.Flowers==16268 && s.Beyond==15505 && s.Spikes==627 && s.Captured.size()==12320);
    assert(s.Bilberry.size()==1739 && s.EarlyBilberry==100 && s.Moss.size()==610);
    int worn=0;
    for (const auto& p:s.Moss) worn+=std::hypot(std::max({0.,-p.X,p.X-65.}),p.Y)<1.06;
    assert(worn==1);
    constexpr int forms[]={162,140,563,687,853,870,316,292,1031,1360,1639,1216,420,235,93,227,968,1248};
    for (int k=0;k<18;++k) assert(s.ValePlants[k].Num()==forms[k]);
}
