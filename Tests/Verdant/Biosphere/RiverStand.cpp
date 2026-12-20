// WalkReplay.py scratch --passage. Put scratch first on the include path.
#include "WoodlandFixture.h"
#include "Verdant/Biosphere/BankRead.h"
#define check(expr) static_assert(false,"engine macro")
#include "Verdant/Biosphere/BankBed.h"
#undef check
#include <memory>

namespace J=Verdant::CoveSelection;
namespace Bed147=W::BankBed;
using Plan=W::BankStand;

static void Corners()
{
    for (int sign:{-1,1})
    {
        const auto patch=[](int i,int){return i>=0;};
        const auto base=[](int,int){return 5.;};
        for (int variant=0;variant<5;++variant)
        {
            const auto read=[=](int i,int j)->std::optional<Bed147::Vertex>{
                if (i<0) return {};
                if (i==2 && j==sign)
                {
                    if (variant==1) return {};
                    if (variant==2) return Bed147::Vertex{5.,5.,.001};
                    if (variant==3) return Bed147::Vertex{5.3,5.3,-.01};
                    if (variant==4) return Bed147::Vertex{5.,5.002,-.01};
                }
                return Bed147::Vertex{5.,5.,-.01};
            };
            const auto q=Bed147::Inspect(sign*.12,sign*.08,1.174,3.774,202,1.,patch,read,base);
            assert(q.Dry==(variant==0));
        }
    }
}

int main()
{
    Corners();
    auto w=J::ForestFor({204,512.,84.},J::Wildwood.Digest);
    auto s=std::make_unique<WoodlandFixture>(w);
    W::BeltMix mix;
    assert(mix.Build(w,.64f,[&](double x,double y,double r){return s->Clear(x,y,r);},true));
    assert(mix.Rows().size()==8922 && mix.Stats().Physical==8594);
    const auto old=mix;
    const auto prior=Plan::ParentStamp(mix.Rows());
    W::Canopy stock;
    for (const auto& a:mix.Rows()) assert(stock.Add(a.Tree));
    // Run this same fixture under both UE target FP modes. The original
    // stands differ at the bit level, so check each signature independently.
#if defined(_M_FP_FAST)
    assert(prior==0x8b989659018a0048ull);
    assert(stock.Freeze(w) && stock.Snapshot()==0x37f8dcdcd38c090eull);
#else
    assert(prior==0x08530eee1572c032ull);
    assert(stock.Freeze(w) && stock.Snapshot()==0x7a44f0a524e30890ull);
#endif
    const Plan::Permit key{11,prior,w.Field.Seed,w.Producer,w.Digest,204,1,true,true,true};
    const std::span<const Coast::RillPoint> course{s->River.Path.data(),size_t(s->Course.Num())};
    Plan rejected;
    auto wrong=key;wrong.Parents=stock.Snapshot();
    assert(!rejected.Begin(wrong,w,mix,course));
    const auto base=[&](int i,int j){return .01*w.HeightCm(V::Index(i+128,j+128));};
    const auto patch=[&](int i,int j){return s->Patches.contains({i,j});};
    std::map<std::pair<int,int>,Bed147::Vertex> grid;
    for (const auto& [u,v]:s->Patches)
    for (int i=u*16;i<=u*16+16;++i)
    for (int j=v*16;j<=v*16+16;++j)
    {
        if (grid.contains({i,j})) continue;
        const double h=s->Base(.25*i,.25*j);
        const auto n=s->River.Vertex(s->Field,.25*i,.25*j,h);
        const auto p=W::FreshBank::Packed(float(100.*(n.Bed+n.Depth)),float(100.*n.Depth),n.Gravel,n.Wet,h<.69);
        if (p && p->Valid()) grid[{i,j}]={n.Bed,p->Z,p->Upper};
        else grid[{i,j}]={};
    }
    const auto fine=[&](int i,int j)->std::optional<Bed147::Vertex>{
        const auto it=grid.find({i,j});
        if (it==grid.end()) return {};
        return it->second;
    };
    const auto seat=[&](double x,double y,double r,double crown,unsigned code,double scale){
        if (!s->Clear(x,y,r,false)) return Plan::Seat{};
        const auto q=Bed147::Inspect(x,y,r,crown,code,scale,patch,fine,base);
        if (q.Dry && Bed147::Flood(course,x,y,q.Z-q.Below,r)) return Plan::Seat{};
        return q;
    };
    Plan plan;
    assert(plan.Begin(key,w,mix,course));
    while (!plan.Ready()) assert(plan.Step(key,w,seat,13));
    const auto offers=plan.Resolve(key,w);
    assert(offers && !offers->empty());
    unsigned sides[2]{};
    for (const auto& q:*offers)
    {
        const auto& p=q.Row.Tree;
        assert(q.Ground.Dry && q.Ground.Clear && std::abs(p.Z-s->Ground(p.X,p.Y))<.0001);
        if (q.Section.Distance<13. && Art::Find(p.Form)->Class==Art::Age::Mature) ++sides[q.Section.Side>0];
    }
    W::Canopy trees;
    assert(plan.Merge(key,w,mix,trees));
    assert(!plan.Merge(key,w,mix,trees));
    assert(trees.Count()==8922+offers->size() && 8594+offers->size()==mix.Stats().Physical);
    unsigned n=0;
    for (size_t k=0;k<trees.Count();++k)
    {
        const auto p=trees.Parent(k).value();
        assert(p.Id==mix.Rows()[k].Tree.Id && p.Z==mix.Rows()[k].Tree.Z);
        if (plan.Find(p.Id)) continue;
        const auto& a=old.Rows()[n++].Tree;
        assert(a.Id==p.Id && a.Form==p.Form && a.X==p.X && a.Y==p.Y && a.Z==p.Z && a.Scale==p.Scale && a.Yaw==p.Yaw);
    }
    std::printf("Wildwood baseline=%u added=%zu mature_inside13=%u,%u bodies=%u native=0\n",
                n,offers->size(),sides[0],sides[1],mix.Stats().Physical);
    assert(n==8922 && offers->size()==108 && sides[0]==46 && sides[1]==40);
}
