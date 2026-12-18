#include "WindwardFixture.h"
#include <algorithm>
#include <chrono>
#include <cstdio>

using namespace Verdant::Biosphere;
namespace Lens=Unwritten::Perception;

// Compare the optimized corridor with an exhaustive scan using the same
// 4.35 m radius as FWindwardStand. Retain a fixed flower and ford window.
struct Masks
{
    Bank Filter;
    const Fixture& Scene;
    explicit Masks(const Request& r,const Fixture& f):Scene(f)
    {
        for (int k=1;k<f.River.Count;++k)
        {
            const auto& a=f.River.Path[k-1];
            const auto& b=f.River.Path[k];
            assert(Filter.Include(r,a.X,a.Y,b.X,b.Y));
        }
        for (int i=-10;i<=34;++i)
        for (int j=-10;j<=34;++j)
        {
            const double x=r.X*12+i*.5,y=r.Y*12+j*.5;
            double best=5.8;
            for (int k=1;k<f.River.Count;++k)
            {
                const auto& a=f.River.Path[k-1];
                const auto& b=f.River.Path[k];
                const double u=b.X-a.X,v=b.Y-a.Y;
                const double t=Mosaic::Sat(((x-a.X)*u+(y-a.Y)*v)/(u*u+v*v));
                best=std::min(best,std::hypot(x-a.X-t*u,y-a.Y-t*v)-4.35);
            }
            assert(std::abs(best-Filter.Distance(x,y))<1.e-10);
        }
    }
    bool Current() const {return true;}
    std::optional<Distances> DistancesAt(double x,double y) const {return Distances{Filter.Distance(x,y),{}};}
    std::optional<bool> Clear(double x,double y,double pad) const {return TrialClear(Filter.Distance(x,y),x,y,pad);}
    std::optional<bool> Removed(Key) const {return false;}
};

int main()
{
    const Fixture f(1166);
    std::array<Request,3> route{{{f.Field,7,-1,-2,1,1},{f.Field,7,1,0,1,1},{f.Field,7,4,0,1,1}}};
    std::array<Masks,3> masks{Masks(route[0],f),Masks(route[1],f),Masks(route[2],f)};
    using Clock=std::chrono::steady_clock;
    std::array<std::vector<Plant>,3> reference;
    unsigned long long serial=0;
    for (int k:{0,1,2,1,0,2})
    {
        const auto& r=route[k];
        Lens::FToken token{{{r.Field.Seed,7,512.,84.,21,1,true},r.X,r.Y,TileStage},
                            1,++serial,Lens::EChannel::Prepared};
        Lens::FChannelState state{};
        assert(state.Begin(token,10,Lens::World));
        Prepared payload;
        const auto begin=Clock::now();
        assert(payload.Build(r,token,Landscape{f,masks[k]})==Status::Ready);
        const auto us=std::chrono::duration<double,std::micro>(Clock::now()-begin).count();
        auto tile=payload.Resolve(token);
        assert(tile && tile->Count>0 && state.Confirm(token,11,true) && state.Activate(token,13,true));
        auto stale=token;
        ++stale.Id.X;
        assert(!payload.Resolve(stale));
        stale=token; ++stale.Epoch;
        assert(!payload.Resolve(stale));
        stale=token; ++stale.Id.Recipe.Overrides;
        assert(!payload.Resolve(stale));
        const Lens::FPoint center{r.X*12.+6.,r.Y*12.+6.,10.};
        const Lens::FBounds bounds{center,{6.,6.,100.},1.};
        const Lens::FPlayer pawns[]={{{500.,500.,5.},3.},{center,3.}};
        const Lens::FView views[2]{}; // unknown projection must stay conservative
        for (int n:{0,1,2})
        {
            const auto d=Lens::Evaluate(bounds,{std::span(views).first(n),pawns,Lens::Lighting,1,true});
            assert((d.Required&Lens::PhysicalChannels)==Lens::PhysicalChannels && d.PlayerUnion==2);
            assert(!n || (d.Required&Lens::Lighting)==Lens::Lighting);
            assert(d.DirectViews==unsigned((1<<n)-1));
            {
                std::vector<Plant> local;
                const bool visible=n && (d.Required&Lens::Bit(Lens::EChannel::Visual));
                if (visible)
                    assert(Offer(*tile,[](Herb,int){return true;},[&](const Plant& p){
                        local.push_back(p);
                    }));
                else assert(local.empty());
                if (reference[k].empty()) reference[k].assign(tile->Plants().begin(),tile->Plants().end());
                assert(std::ranges::equal(tile->Plants(),reference[k]));
                if (visible) assert(local==reference[k]);
            }
        }
        assert(!state.Retire(12,false) && !state.Retire(13,true));
        assert(state.Retire(13,false) && !state.Release(token,true,false,0) && state.Release(token,true,true,0));
        std::printf("tile=(%d,%d) local_segments=%d/%d accepted=%d prep_us=%.2f",r.X,r.Y,
            masks[k].Filter.Count,f.River.Count-1,tile->Count,us);
        for (int i=0;i<SpeciesCount;++i)
            if (tile->Mix.Counts[i]) std::printf(" %s=%d",Library[i].Name,tile->Mix.Counts[i]);
        std::printf("\n");
    }
    std::printf("PASS prepared_bytes=%zu guards=%d\n",sizeof(Prepared),int(serial));
}
