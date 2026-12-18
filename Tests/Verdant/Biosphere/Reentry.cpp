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
    bool Covers(const Request& r) const {return Filter.Covers(r);}
    bool Current() const {return true;}
    std::optional<Distances> DistancesAt(double x,double y) const {return Distances{Filter.Distance(x,y),{}};}
    std::optional<bool> Clear(double x,double y,double pad) const {return TrialClear(Filter.Distance(x,y),x,y,pad);}
    std::optional<bool> Removed(Key) const {return false;}
};

// Match Core's Valley.py station interpolation. Test root pivots
// only at 83 degrees horizontal FOV, assuming a 16:9 frame.
// This excludes frustum misses. It does not prove visibility through terrain.
struct Station
{
    struct Point { double X,Y,H; };
    Point Start,End,Aim;
    int Check(const Fixture& f,const Tile& tile) const
    {
        const auto height=[&](Point p){return f.Ground(p.X,p.Y)+p.H;};
        const double z=height(Start),rise=height(End)-z,focus=height(Aim);
        int frames=0;
        std::array<int,13> counts{};
        for (int step=0;step<=96;step+=8)
        {
            const double t=1.-std::abs(48-step)/48.;
            const double x=Start.X+(End.X-Start.X)*t,y=Start.Y+(End.Y-Start.Y)*t,h=z+rise*t;
            const double ax=Aim.X-x,ay=Aim.Y-y,az=focus-h;
            const double d=std::hypot(ax,ay),length=std::hypot(d,az);
            int inFrame=0;
            for (const Plant& p:tile.Plants())
            {
                const double a=p.X-x,b=p.Y-y,c=p.Z-h;
                const double forward=(a*ax+b*ay+c*az)/length;
                const double right=(b*ax-a*ay)/d;
                const double up=(c*d-(a*ax+b*ay)*az/d)/length;
                const double w=forward*std::tan(41.5*3.141592653589793/180.);
                if (std::abs(right)<w && std::abs(up)<w*9./16.) ++inFrame;
            }
            counts[step/8]=inFrame;
            if (inFrame) ++frames;
        }
        assert(std::equal(counts.begin(),counts.end(),counts.rbegin()));
        const auto [lo,hi]=std::minmax_element(counts.begin(),counts.end());
        std::printf("root_frames=%d/13 range=%d..%d ",frames,*lo,*hi);
        return frames;
    }
};
constexpr Station Ford{{-6.14,-16.93,1.60},{-9.47,-16.40,1.60},{-15.80,-14.70,.30}};
constexpr Station Grove{{11.09,.57,1.67},{24.39,.57,1.67},{37.30,0.,1.80}};
constexpr Station Meadow{{44.34,.57,1.56},{56.34,.57,1.56},{62.14,1.77,.55}};

int main()
{
    const Fixture f(1166);
    const std::array route{TrialWindow(f.Field,Window::Ford),TrialWindow(f.Field,Window::Grove),
                           TrialWindow(f.Field,Window::Meadow)};
    constexpr std::array stations{Ford,Grove,Meadow};
    // The old window passes placement but misses the entire upstream route.
    {
        const Request old{f.Field,7,-1,-2,1,1};
        const Masks prior(old,f);
        Tile tile;
        assert(Prepare(old,Landscape{f,prior},tile)==Status::Ready && tile.Count>0);
        std::printf("old_ford=%d ",tile.Count);
        assert(Ford.Check(f,tile)==0);
        std::puts("");
        assert(Prepare(route[0],Landscape{f,prior},tile)==Status::Incomplete);
        assert(!tile.Count && !tile.Mix.Revision);
    }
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
        if (reference[k].empty())
        {
            const int frames=stations[k].Check(f,*tile);
            assert(k==0 ? frames==13 : frames>0);
        }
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
        if (serial==1)
        {
            // Even a self-consistent live ticket cannot validate the wrong
            // terrain or cached bank index. Reuse a successful payload.
            auto wrong=r;
            auto other=token;
            ++wrong.Field.Seed;
            ++other.Id.Recipe.Seed;
            assert(payload.Build(wrong,other,Landscape{f,f})==Status::Incomplete);
            assert(!payload.Resolve(token) && !payload.Resolve(other));
            assert(payload.Build(r,token,Landscape{f,masks[1]})==Status::Incomplete);
            assert(!payload.Resolve(token));
            for (double Coast::Field::*dim:{&Coast::Field::Radius,&Coast::Field::Relief})
            {
                auto changed=r;
                ++(changed.Field.*dim);
                Tile rejected;
                assert(Prepare(changed,Landscape{f,masks[0]},rejected)==Status::Incomplete);
                assert(!rejected.Mix.Revision && !rejected.Count);
            }
        }
    }
    std::printf("PASS prepared_bytes=%zu guards=%d\n",sizeof(Prepared),int(serial));
}
