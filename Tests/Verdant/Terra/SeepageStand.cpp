// Build with WITH_EDITOR=0. Generate the test-only retained method
// includes with Biosphere/WalkReplay.py <scratch> --passage. This path
// only runs the signed water and stone pass before Wildwood::Grow.
#include "Verdant/Terra/AreteSeepage.h"
#include "Verdant/Terra/Cuesta.h"
#if defined(TERRA_FELLS)
#include "Verdant/Terra/Fells.h"
#endif
#include "../Biosphere/WoodlandFixture.h"

namespace S=V::Seepage;
namespace R=V::AreteSeepage;
using Disc=StockFixture::Rock;
static void Walk(const std::vector<Disc>& bodies)
{
    const auto gap=[&](double x,double y,double u=0.,double v=0.)
    {
        double best=500.;
        for (const auto& m:bodies)
        {
            const double t=std::clamp(((m.X-x)*u+(m.Y-y)*v)/std::max(1.e-15,u*u+v*v),0.,1.);
            best=std::min(best,std::hypot(m.X-x-u*t,m.Y-y-v*t)-m.R-.44);
        }
        return best;
    };
    double starts=500.;
    for (int i=0;i<8;++i)
        starts=std::min(starts,gap(-2.5*(i/3),2.5*((i+1)%3-1)));
    const double forward=gap(0.,0.,47.718,0.);
    const double across=gap(47.718,0.,0.,3.463);
    const double resume=gap(47.718,3.463,8.84,0.);
    std::printf("gaps m %.4f %.4f %.4f %.4f %.4f\n",gap(0.,0.),starts,forward,across,resume);
    assert(std::min({starts,forward,across,resume})>0.);
}

static auto Stand(const V::World& w)
{
    namespace F=Verdant::Wildwood;
    PassageStand stock(PassageStand::WaterOnly{},w,[](const auto& land,const auto& r,const auto& q)
    {
#if defined(TERRA_FELLS)
        if (land.Producer==V::Fells::Producer) return V::Fells::Inspect(land.Field,8,land,r,q).has_value();
#endif
        if (land.Producer==V::Cuesta::Producer) return V::Cuesta::Inspect(land.Field,8,land,r,q).has_value();
        if (land.Producer==R::Producer) return R::Inspect(land.Field,8,land,r,q).has_value();
        if (land.Producer==V::Aretes::Producer) return V::Aretes::Inspect(land.Field,8,land,r,q).has_value();
        if (land.Producer==S::Producer) return S::Inspect(land.Field,8,land,r,q).has_value();
        if (land.Field.Seed==232) return V::Corries::Inspect(land.Field,8,land,r,q).has_value();
        return V::Uplands::Inspect(land.Field,8,land,r,q).has_value();
    });
    assert(stock.Trees.empty());
    const auto free=[&](double x,double y,double r)
    {
        for(const auto& a:stock.Course)
            if (std::hypot(x-.01*a.X,y-.01*a.Y)<13.+r) return false;
        for(const auto& a:stock.Stones)
            if (std::hypot(x-a.X,y-a.Y)<a.R+r) return false;
        return true;
    };
    auto occupied=stock.Stones;
    W::Canopy canopy;
    std::uint64_t signature=14695981039346656037ull;
    for(int j=-F::Limit;j<F::Limit;++j)
    for(int i=-F::Limit;i<F::Limit;++i)
    {
        const auto p=F::Grow(w,i,j,.64f,free);
        if (!p) continue;
        assert(canopy.Add(*p));
        const auto* shape=Art::Find(p->Form);
        if (shape->Intent==Art::Collision::ExistingProxy)
        {
            const double theta=p->Yaw*std::numbers::pi/180.;
            const double a=p->Scale*std::cos(theta),b=p->Scale*std::sin(theta);
            occupied.push_back({p->X+.04*a+.02*b,p->Y+.04*b-.02*a,shape->TrunkRadiusM*p->Scale});
        }
        const auto* crown=Art::CrownFor(p->Form,p->Id);
        signature=((signature^p->Id)*1099511628211ull^(p->Form*4+(crown?crown->Slot:0u)))*1099511628211ull;
    }
    assert(canopy.Freeze(w) && canopy.Current(w));
    const auto physical=occupied.size()-stock.Stones.size();
    std::printf("seed %u producer %08x boulders %d shingle %zu trees %zu physical %zu id %llx\n",
        w.Field.Seed,w.Producer,stock.Boulders,stock.Stones.size()-stock.Boulders,canopy.Count(),physical,
        static_cast<unsigned long long>(signature));
    const bool study=w.Producer==S::Producer;
#if defined(TERRA_FELLS)
    if (w.Producer==V::Fells::Producer)
    {
        assert(w.Digest==V::Fells::Signature && stock.Boulders==1810 && stock.Stones.size()==1810+956);
        assert(canopy.Count()==1121 && physical==1053 && signature==0x41539475c8ac4dcaull);
        std::printf("Fells canopy=%llx\n",static_cast<unsigned long long>(canopy.Snapshot()));
    }
    else
#endif
    if (w.Producer==V::Cuesta::Producer)
    {
        assert(w.Digest==V::Cuesta::Signature && stock.Boulders==1948 && stock.Stones.size()==1948+956);
        assert(canopy.Count()==1397 && physical==1310 && signature==0x73759023e16cbb8dull);
        std::printf("snapshot=%llx\n",static_cast<unsigned long long>(canopy.Snapshot()));
    }
    else if (w.Digest==V::Aretes::Signature)
    {
        assert(stock.Boulders==1901 && stock.Stones.size()==1901+956);
        const bool fresh=w.Producer==R::Producer;
        assert(canopy.Count()==(fresh?1441u:1446u) && physical==(fresh?1362u:1366u));
        assert(signature==(fresh?0x3b999b13c20cec1eull:0x128116e085d8e493ull));
        std::printf("snapshot=%llx\n",static_cast<unsigned long long>(canopy.Snapshot()));
    }
    else if (w.Field.Seed==204)
    {
        assert(stock.Boulders==1910 && stock.Stones.size()==1910+956);
        assert(canopy.Count()==(study?1604u:1608u) && physical==(study?1539u:1541u));
        assert(signature==(study?0x4d723532562ef23aull:0x6911f098e9386a2bull));
    }
    else
    {
        assert(stock.Boulders==1537 && stock.Stones.size()==1537+1453);
        assert(canopy.Count()==(study?1011u:1008u) && physical==(study?933u:932u));
        assert(signature==(study?0xbdc0c2eb7dc89b73ull:0xb87cdc07da1d1bcbull));
    }
    Walk(occupied);
    return canopy;
}

static void Ridge()
{
    const Coast::Field field{204,512.,84.};
    const auto old=V::Aretes::Generate(field),trial=R::Generate(field);
    const auto a=Stand(old),b=Stand(trial);
    assert(!a.Current(trial) && !b.Current(old));
    const auto cut=V::Cuesta::Generate(field);
    const auto c=Stand(cut);
    assert(!c.Current(trial) && !c.Current(old) && !a.Current(cut) && !b.Current(cut));
#if defined(TERRA_FELLS)
    const auto fell=V::Fells::Generate(field);
    const auto d=Stand(fell);
    assert(!a.Current(fell) && !b.Current(fell) && !c.Current(fell));
    assert(!d.Current(old) && !d.Current(trial) && !d.Current(cut));
#endif
    using Key=std::uint64_t;
    std::map<Key,W::Stem> prior;
    for (size_t i=0;i<a.Count();++i)
    {
        const auto p=*a.Parent(i);
        assert(prior.emplace(p.Id,p).second);
    }
    int added=0,changed=0,newBodies=0,lostBodies=0;
    const auto body=[](const W::Stem& p){return Art::Find(p.Form)->Intent==Art::Collision::ExistingProxy;};
    for (size_t i=0;i<b.Count();++i)
    {
        const auto p=*b.Parent(i);
        const auto it=prior.find(p.Id);
        if (it==prior.end()) {++added;newBodies+=body(p);continue;}
        const auto& q=it->second;
        assert(p.X==q.X && p.Y==q.Y && p.Z==q.Z);
        changed+=p.Form!=q.Form;
        newBodies+=body(p) && !body(q);
        lostBodies+=body(q) && !body(p);
        prior.erase(it);
    }
    for(const auto& [key,p]:prior) lostBodies+=body(p);
    assert(prior.size()==38 && added==33 && changed==25 && lostBodies==35 && newBodies==31);
    std::printf("lost=%zu added=%d forms=%d bodies removed=%d added=%d\n",
        prior.size(),added,changed,lostBodies,newBodies);
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Ridge();
#if !defined(TERRA_FELLS)
    for (unsigned seed:{204u,232u})
    {
        const Coast::Field f{seed,512.,84.};
        const auto old=seed==204?V::Drumlins::Generate(f):V::Corries::Generate(f);
        const auto study=S::Generate(f);
        const auto a=Stand(old),b=Stand(study);
        assert(!a.Current(study) && !b.Current(old));
    }
#endif
}
