#include "WindwardFixture.h"
#include <bit>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <random>
#include <set>

using namespace Verdant::Biosphere;
namespace Lens = Unwritten::Perception;
using Position=std::pair<int,int>;
using Plants=std::vector<Plant>;
using Region=std::map<Position,Plants>;
using Clock=std::chrono::steady_clock;

static Key Digest(const Region& plots)
{
    Key h=14695981039346656037ull;
    auto feed=[&](Key v){
        for (int i=0;i<8;++i) { h^=v&255;h*=1099511628211ull;v>>=8; }
    };
    for (const auto& [at,plants]:plots)
    {
        feed(Key(at.first)); feed(Key(at.second)); feed(plants.size());
        for (const auto& p:plants)
        {
            feed(p.Id);feed(Key(p.Kind));
            for (double v:{p.X,p.Y,p.Z,p.East,p.North,p.YawDegrees,p.Scale,p.Height,p.Pad,p.Space,p.Suitability})
                feed(std::bit_cast<Key>(v));
        }
    }
    return h;
}

static void Validate(const Request& r,const Fixture& land,const Tile& t)
{
    assert(t.Mix.Revision==1 && t.Count<=Capacity);
    std::array<std::uint16_t,SpeciesCount> counts{};
    Key last=0;
    for (auto& p:t.Plants())
    {
        assert(p.Id>last && p.Kind!=Herb::Count);
        last=p.Id;
        ++counts[int(p.Kind)];
        assert(std::floor(p.X/TileM)==r.X && std::floor(p.Y/TileM)==r.Y);
        assert(p.Suitability>0. && p.Suitability<=1. && p.Pad>0. && p.Height>0.);
        assert(Access(p.X,p.Y,p.Pad) && *land.Clear(p.X,p.Y,p.Pad));
        assert(!land.OnStone(p.X,p.Y,p.Pad));
        double gap;
        land.Cover(p.X,p.Y,gap);
        assert(gap>=p.Pad+.25);
        const double down=land.Ground(p.X,p.Y)-p.Z;
        assert(down>0. && down<=.01700001);
        for (int i:{-1,0,1})
        for (int j:{-1,0,1})
        {
            const double h=land.Ground(p.X+i*p.Pad,p.Y+j*p.Pad);
            const double plane=p.Z+p.Pad*(i*p.East+j*p.North);
            assert(h-plane<=.04400001);
            const bool flat=p.Kind==Herb::Shale || p.Kind==Herb::Litter;
            assert(plane-h<=(flat ? .009 : .056)*p.Height);
        }
    }
    assert(t.Mix.Counts==counts);
}

static void InvalidCases(Fixture& f,Request r,const Plant& target,const Plants& original)
{
    Tile t{};
    Landscape land{f,f};
    auto off=r;
    off.Profile=0;
    assert(Prepare(off,land,t)==Status::Off && !t.Mix.Revision);
    for (int v:{1,5,6,8})
    {
        off=r; off.Recipe=v;
        assert(Prepare(off,land,t)==Status::Unsupported);
    }
    off=r;off.Library=2;
    assert(Prepare(off,land,t)==Status::Unsupported);
    off=r;off.X=INT_MAX;
    assert(Prepare(off,land,t)==Status::Unsupported);
    off=r;off.Field.Relief=NAN;
    assert(Prepare(off,land,t)==Status::Unsupported);
    assert(!Windward(f.Field,0,0,9.,NAN,0.,0.,0.,1.).Valid());
    assert(!Windward(f.Field,0,0,9.,0.,0.,0.,2.,1.).Valid());
    f.HideAll=true;
    assert(Prepare(r,land,t)==Status::Ready && !t.Count && t.Mix.Revision==1);
    f.HideAll=false;
    f.Deleted=target.Id;
    assert(Prepare(r,land,t)==Status::Ready && t.Count+1==int(original.size()));
    for (auto& p:t.Plants())
        assert(p.Id!=target.Id && std::find(original.begin(),original.end(),p)!=original.end());
    f.Deleted=0;
    assert(Prepare(r,land,t)==Status::Ready && std::ranges::equal(t.Plants(),original));
    f.Remaining=25; // cancel immediately before commit
    assert(Prepare(r,land,t)==Status::Cancelled && !t.Count && !t.Mix.Revision);
    f.Remaining=-1;
    f.Missing=true;
    assert(Prepare(r,land,t)==Status::Incomplete && !t.Mix.Revision);
    f.Missing=false;
    assert(Prepare(r,land,t)==Status::Ready);
    int offered=0;
    assert(!Offer(t,[](Herb,int){return false;},[&](const Plant&){++offered;}) && !offered);
    assert(Offer(t,[](Herb,int){return true;},[&](const Plant& p){assert(p==original.at(offered++));}));
    assert(offered==t.Count);
    Lens::FToken token{{{r.Field.Seed,7,r.Field.Radius,r.Field.Relief,12,1,true},
                        r.X,r.Y,LocalId(0,0,255)},8,91,Lens::EChannel::Prepared};
    assert(Matches(r,token,token) && !token.Id.LegacyChunk(Unwritten::Streaming::ELayer::Vegetation));
    for (int test=0;test<6;++test)
    {
        auto bad=token;
        switch(test)
        {
            case 0: ++bad.Serial;break;
            case 1: ++bad.Epoch;break;
            case 2: ++bad.Id.Recipe.Overrides;break;
            case 3: ++bad.Id.Recipe.Assets;break;
            case 4: ++bad.Id.X;break;
            default: bad.Channel=Lens::EChannel::Visual;break;
        }
        assert(!Matches(r,token,bad));
    }
}

static void Regional()
{
    Coast::Field f{1166,512.,84.};
    auto open=Windward(f,40.,5.,9.,0.,0.,0.,0.,18.);
    auto forest=Windward(f,40.,5.,9.,0.,0.,0.,1.,18.);
    auto wet=Windward(f,40.,5.,9.,0.,0.,0.,0.,.4);
    auto coast=Windward(f,40.,5.,.85,0.,0.,0.,0.,18.,1.);
    auto alpine=Windward(f,40.,5.,83.,.25,0.,0.,0.,18.);
    auto mix=[&](Site s){assert(s.Valid());return CommunityAt(f,40.,5.,s);};
    assert(mix(wet).Riparian>mix(open).Riparian && mix(wet).Wetland>mix(open).Wetland);
    assert(mix(coast).Shore>mix(open).Shore && mix(alpine).Alpine>mix(open).Alpine);
    assert(mix(forest).Forest>mix(open).Forest && mix(forest).Meadow<mix(open).Meadow);
    std::array<int,SpeciesCount> totals{};
    for (const auto& s:{open,forest,wet,coast,alpine})
        for (int n=0;n<2048;++n)
        {
            auto choice=Choose(s,mix(s),(n+.5)/2048.);
            assert(choice.Kind!=Herb::Count);
            ++totals[int(choice.Kind)];
        }
    for (int n:totals) assert(n>0);
    double last=0.;
    for (int i=0;i<=400;++i)
    {
        const auto s=Windward(f,40.,5.,9.,0.,0.,0.,.25,i*.02);
        double band=mix(s).Riparian;
        if (i) assert(band<=last && last-band<.006);
        last=band;
    }
}

static Key Survey(unsigned seed,bool manifest)
{
    Fixture f(seed);
    Landscape land{f,f};
    std::vector<Position> walk;
    // Same windows on every recipe. Visit one strip along the fitted bank
    // as well as the central ford, forest and clearing-to-coast route.
    for (int y=-3;y<3;++y)
    for (int x=-2;x<6;++x) walk.emplace_back(x,y);
    for (int k=3;k+3<f.River.Count;k+=5)
    {
        const auto& p=f.River.Path[k];
        Position at{int(std::floor(p.X/12)),int(std::floor(p.Y/12))};
        if (std::find(walk.begin(),walk.end(),at)==walk.end()) walk.push_back(at);
    }
    Region first;
    std::vector<double> warm,cold;
    int peak=0;
    for (int pass=0;pass<3;++pass)
    {
        if (pass==1) std::reverse(walk.begin(),walk.end());
        if (pass==2) std::shuffle(walk.begin(),walk.end(),std::mt19937(913));
        Region now;
        for (const auto& [x,y]:walk)
        {
            Request r{f.Field,7,x,y,1,1};
            Tile t{};
            const auto start=Clock::now();
            const auto status=Prepare(r,land,t);
            const double us=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
            assert(status==Status::Ready);
            (pass ? warm : cold).push_back(us);
            if (!pass) Validate(r,f,t);
            now[{x,y}]=Plants(t.Plants().begin(),t.Plants().end());
            peak=std::max(peak,t.Count);
        }
        if (!pass) first=std::move(now);
        else assert(now==first && Digest(now)==Digest(first));
    }
    std::vector<Plant> accepted;
    std::set<Key> ids;
    std::array<int,SpeciesCount> counts{};
    int gaps=0,adjacent=0,bank=0;
    double minClearance=100.,maxDown=0.;
    for (const auto& [at,plants]:first)
    {
        if (plants.empty()) ++gaps;
        for (const auto& p:plants)
        {
            assert(ids.insert(p.Id).second);
            maxDown=std::max(maxDown,f.Ground(p.X,p.Y)-p.Z);
            if (f.DistancesAt(p.X,p.Y)->Channel<5.8) ++bank;
            for (const auto& q:accepted)
            {
                assert(!Overlap(p,q));
                double gap=std::hypot(p.X-q.X,p.Y-q.Y)-p.Space-q.Space;
                minClearance=std::min(minClearance,gap);
                if (gap<2. && (std::floor(q.X/12)!=at.first || std::floor(q.Y/12)!=at.second)) ++adjacent;
            }
            accepted.push_back(p);
            ++counts[int(p.Kind)];
            if (manifest) std::printf("plant,%d,%d,%016llx,%s,%.9f,%.9f,%.9f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
                at.first,at.second,p.Id,Library[int(p.Kind)].Name,p.X,p.Y,p.Z,p.East,p.North,
                p.YawDegrees,p.Scale,p.Height,p.Pad,p.Space);
            if (manifest)
            {
                const auto s=land.Read(p.X,p.Y);
                assert(s.Valid() && s.Origin==Source::WindwardProxy);
                std::printf("%s,%016llx,%.17g,%.17g,%.17g,%.17g\n",
                    p.Kind==Herb::Sapling ? "niche" : "proxy",p.Id,
                    s.Sun,s.Patch.Water,s.Patch.Drainage,s.Salt);
            }
        }
    }
    assert(adjacent && accepted.size()>100 && minClearance>=0.);
    const auto& [pos,group]=*std::max_element(first.begin(),first.end(),[](auto& a,auto& b){
        return a.second.size()<b.second.size();});
    InvalidCases(f,{f.Field,7,pos.first,pos.second,1,1},group.front(),group);
    const auto digest=Digest(first);
    std::printf("tiles=%zu digest=%016llx accepted=%zu peak=%d empty=%d near_bank=%d seam_pairs=%d min_space_m=%.5f max_sink_mm=%.2f\n",
        walk.size(),digest,accepted.size(),peak,gaps,bank,adjacent,minClearance,1000.*maxDown);
    for (int i=0;i<SpeciesCount;++i) std::printf("%s=%d ",Library[i].Name,counts[i]);
    std::printf("\n");
    for (auto* times:{&cold,&warm})
    {
        std::sort(times->begin(),times->end());
        const auto q=[&](double fraction){return times->at(std::size_t(std::ceil(times->size()*fraction))-1);};
        std::printf("%s tile_us n=%zu p50=%.2f p95=%.2f p99=%.2f worst=%.2f\n",
            times==&cold ? "first" : "reentry",times->size(),q(.50),q(.95),q(.99),times->back());
    }
    return digest;
}

int main(int argc,char**)
{
    Regional();
    std::set<Key> results;
    for (unsigned seed:{1166u,31u,109u}) results.insert(Survey(seed,argc==2 && seed==1166));
    assert(results.size()==3);
    std::printf("PASS tile_bytes=%zu scratch_array_bytes=%zu\n",sizeof(Tile),sizeof(Prospect)*Capacity);
}
