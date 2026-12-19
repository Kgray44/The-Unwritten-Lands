// Isolated Corries replay. Run Tests/Verdant/Biosphere/WalkReplay.py
// <scratch> --passage first. Include Source/UnwrittenLands, <scratch> and
// Source/UnwrittenLands/Landscape in that order. Keep assertions on.
// The native survey still owns all collision, live water and final grants.
#include "../../Source/UnwrittenLands/Wildlife/WildCove.h"
#include "../../Source/UnwrittenLands/Wildlife/WildHerd.h"
#include "../../Source/UnwrittenLands/Wildlife/WildBark.h"
#include "../../Source/UnwrittenLands/Hydrology/Section.h"
#include "../../Source/UnwrittenLands/Verdant/Wildwood.h"
#include "../../Source/UnwrittenLands/Verdant/Arbor/Broadleaf.h"
#include "../Verdant/Biosphere/PassageStand.h"
#include <cstdio>
#ifdef NDEBUG
#error Enable assertions
#endif

namespace V=Terra::Valley;
namespace C=Wilds::Cove;
namespace A=Verdant::Arbor::Stand;
namespace F=Verdant::Wildwood;

static void CheckIdentity(V::World& world)
{
    static_assert(V::Corries::Producer==0x54530110u && V::Corries::Signature==0x996ef6ceu);
    assert(C::Reference(&world,1) && !C::Reference(nullptr,1) && !C::Reference(&world,2));
    assert(C::Policy(8,true) && !C::Policy(8,false) && C::Policy(7,false) && !C::Policy(9,true));
    const auto field=world.Field;
    world.Field.Seed=204;
    assert(!C::Reference(&world,1));
    world.Field=field;
    world.Field.Radius=256.;
    assert(!C::Reference(&world,1));
    world.Field=field;
    world.Field.Relief=83.;
    assert(!C::Reference(&world,1));
    world.Field=field;
    world.Producer=V::Drumlins::Producer;
    assert(!C::Reference(&world,1));
    world.Producer=V::Corries::Producer;
    world.Digest=V::Corries::Reference.Terrain.Digest; // pre-carve parent
    assert(!C::Reference(&world,1));
    world.Digest=V::Corries::Signature;
    assert(C::Reference(&world,1));
}

int main()
{
    auto world=V::Corries::Generate({232,512.,84.});
    CheckIdentity(world);
    int reaches=0;
    PassageStand stand(PassageStand::WaterOnly{},world,[&](const auto& w,const auto& r,const auto& q)
    {
        if (!V::Corries::Inspect(w.Field,8,w,r,q)) return false;
        auto missing=q;
        missing.Supply[missing.Supply.size()/2]=0.;
        assert(!V::Corries::Inspect(w.Field,8,w,r,missing));
        for (int i=1;i<r.Count;++i)
        {
            const auto& a=r.Path[i-1];
            const auto& b=r.Path[i];
            for (double wet:{0.,1.})
            {
                const auto s=Confluence::ProjectSection<Coast::RillPoint>({r.Path.data(),size_t(r.Count)},
                    q.Supply,Coast::Discharge::Subdivisions,(a.X+b.X)*.5,(a.Y+b.Y)*.5,wet);
                assert(C::Fitted(r.Count,s.Segment,s.RateM3s) && s.Segment==i-1);
                assert(std::abs(s.RateM3s-q.Target(s.Segment+s.Fraction)*Coast::Supply(wet))<1.e-9);
            }
            ++reaches;
        }
        return true;
    });
    assert(reaches==153 && stand.Course.Num()==154 && stand.Boulders==1537);
    assert(stand.Trees.empty() && stand.Stones.size()==1537+1453);

    // Biosphere's fresh occupancy uses only the newly fitted course,
    // supported rocks and shingle. No previous stand or decorative roots.
    const auto clear=[&](double x,double y,double radius)
    {
        for (const auto& p:stand.Course)
            if (std::hypot(x-.01*p.X,y-.01*p.Y)<13.+radius) return false;
        return !stand.OnStone(x,y,radius);
    };
    std::uint64_t identity=14695981039346656037ull;
    int count=0;
    std::vector<F::Stem> trees;
    for (int j=-F::Limit;j<F::Limit;++j)
    for (int i=-F::Limit;i<F::Limit;++i)
    {
        const auto p=F::Grow(world,i,j,.64f,clear);
        if (!p) continue;
        ++count;
        const auto* crown=A::CrownFor(p->Form,p->Id);
        const auto key=p->Form*4+(crown?crown->Slot:0u);
        identity=((identity^p->Id)*1099511628211ull^key)*1099511628211ull;
        if (A::Find(p->Form)->Intent==A::Collision::ExistingProxy)
            trees.push_back(*p);
    }
    std::printf("Corries %08x trees=%d physical=%zu identity=%016llx reaches=%d\n",
        world.Digest,count,trees.size(),static_cast<unsigned long long>(identity),reaches);
    std::fflush(stdout);
    assert(count==1008 && trees.size()==932 && identity==0xb87cdc07da1d1bcbull);
    const auto read=[&](double x,double y)
    {
        const auto [z,grade,dry]=stand.Sample(x,y,1.);
        double shade=0.;
        for (const auto& p:trees)
            shade+=C::Shade(std::hypot(x-p.X,y-p.Y));
        return C::Read(world,x,y,{z,grade,std::min(shade,1.),2.35f,dry});
    };
    std::sort(trees.begin(),trees.end(),[](const auto& p,const auto& q){
        return p.X*p.X+p.Y*p.Y<q.X*q.X+q.Y*q.Y;
    });
    std::vector<F::Stem> bark;
    int checkedTrees=0,glades=0;
    for (const auto& p:trees)
    {
        if (std::hypot(p.X,p.Y)>80. || checkedTrees>=96 || bark.size()==5) break;
        ++checkedTrees;
        if (std::abs(stand.Ground(p.X,p.Y)-p.Z)>.12 || stand.OnStone(p.X,p.Y,.39)) continue;
        const auto c=read(p.X,p.Y);
        if (!c || Wilds::Fitness(Wilds::Squirrel,*c)<.09) continue;
        if (std::any_of(bark.begin(),bark.end(),[&](const auto& q){
            return std::hypot(p.X-q.X,p.Y-q.Y)<14.5;
        })) continue;
        if (std::none_of(trees.begin(),trees.end(),[&](const auto& q){
            return &p!=&q && std::hypot(p.X-q.X,p.Y-q.Y)<=7.6;
        })) continue;
        const double front=std::atan2(-p.Y,-p.X)-p.Yaw*Wilds::Bark::Circle/360.;
        const auto id=Wilds::Site(world.Field.Seed,8,Wilds::Squirrel,int(std::lround(p.X*10.)),int(std::lround(p.Y*10.)));
        for (int i=0;i<14;++i)
        {
            const Wilds::Bark::Hold grip{front+.39*(i%2?1.:-1.)*((i+1)/2),60.+37.*Wilds::PathUnit(id,i,285u)};
            if (!Wilds::Bark::Clear(grip) ||
                Wilds::Bark::Choose(id,1,grip,grip,true,false,front+Wilds::Bark::Circle*.5).Distance<12.) continue;
            bark.push_back(p);
            break;
        }
    }
    int checked=0;
    for (int i=0;i<76 && checked<12;++i)
    {
        const auto g=Wilds::Herd::Glade(world.Field.Seed,i);
        const auto p=g.Location;
        const auto c=read(p.X,p.Y);
        if (!c || Wilds::Fitness(Wilds::Deer,*c)<.075 || stand.Ground(p.X,p.Y)<3.2) continue;
        if (std::none_of(trees.begin(),trees.end(),[&](const auto& q){
            return std::hypot(p.X-q.X,p.Y-q.Y)<=14.;
        })) continue;
        ++checked;
        const auto family=Wilds::Herd::AtGlade(p,g.Heading);
        if (std::all_of(family.begin(),family.end(),[&](const auto& foot){
            const auto soil=read(foot.X,foot.Y);
            if (!soil || soil->Slope>.28 || stand.OnStone(foot.X,foot.Y,.7)) return false;
            return std::none_of(trees.begin(),trees.end(),[&](const auto& tree){
                return std::hypot(tree.X-foot.X,tree.Y-foot.Y)<1.2;
            });
        }))
        {
            if (glades==0) std::printf("First clearing candidate %.2f,%.2f m (portable only)\n",p.X,p.Y);
            ++glades;
        }
    }
    std::printf("Habitat candidates trunks=%zu family clearings=%d of %d checked\n",bark.size(),glades,checked);
    assert(bark.size()==5 && glades>0);
    std::printf("First climb candidate %.2f,%.2f m (portable only)\n",bark[0].X,bark[0].Y);
}
