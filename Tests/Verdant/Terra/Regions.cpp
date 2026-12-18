#include "Boundary.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Levels.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace
{
using namespace Terra;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start)
{
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
struct Times
{
    std::vector<double> Values;
    void Print(const char* label)
    {
        const auto first=Values.front();
        std::sort(Values.begin(),Values.end());
        auto p=[&](double q){return Values[size_t(std::ceil(q*Values.size()))-1];};
        std::printf("%s n=%zu first_ms=%.4f p50=%.4f p95=%.4f p99=%.4f max=%.4f\n",
            label,Values.size(),first,p(.5),p(.95),p(.99),Values.back());
    }
};
struct Record
{
    Key Id;
    Coast::U32 Hash;
    fs::path Path;
};
struct Fixture
{
    Times input,compute,pack,stream,stage;
    std::vector<Record> files;
    fs::path directory;
    size_t peakReady=0;
    explicit Fixture(const char* path):directory(path)
    {
        if (!fs::create_directory(directory)) throw std::runtime_error("Use a new output directory");
    }
    Tile Make(const TerraTest::Landscape& land,Key key)
    {
        auto time=Clock::now();
        constexpr int N=Erosion::N;
        const int x0=key.X*Extent-Erosion::Halo,y0=key.Y*Extent-Erosion::Halo;
        std::vector<Boundary> data;
        data.reserve(N*N);
        for (int j=0;j<N;++j)
        for (int i=0;i<N;++i) data.push_back(land(x0+i,y0+j));
        input.Values.push_back(ms(time));
        BakeCost cost;
        time=Clock::now();
        const auto tile=RegionalTile(key,[&](int x,int y){return data.at((y-y0)*N+x-x0);},cost);
        compute.Values.push_back(ms(time));
        assert(tile.Valid() && std::abs(cost.BalanceErrorM3)<1.e-8);
        double lo=1.e5,hi=-1.e5,change=0.,peak=0.;
        int protectedCount=0,downhill=0,coast=0,alluvium=0,scree=0,bank=0,bedrock=0;
        for (int j=0;j<Side;++j)
        for (int i=0;i<Side;++i)
        {
            const int x=key.X*Extent+i,y=key.Y*Extent+j;
            const auto& s=tile.At(i,j);
            const double delta=s.ElevationM-s.BaseM;
            assert(std::isfinite(delta) && (s.BaseM>0.)==(s.ElevationM>0.));
            assert(std::abs(std::hypot(s.NormalX,s.NormalY,s.NormalZ)-1.)<1.e-10);
            assert(s.Moisture>=0. && s.Moisture<=1. && s.Exposure>=0. && s.Exposure<=1.);
            assert(s.SedimentM>=0. && s.TalusM>=0. && s.SedimentM>=s.TalusM-1.e-12);
            if (s.Protected)
            {
                assert(!delta && !s.ScourM && !s.SedimentM);
                ++protectedCount;
            }
            if (s.ChannelM && *s.ChannelM<=16.) { assert(!delta); ++bank; }
            if (std::hypot(x,y)<=22. || (x>=0 && std::abs(y)<=10) ||
                (x>=-32 && x<=-17 && y>=42 && y<=55) || s.BaseM<=2.) assert(s.Protected);
            if (s.CoastM && *s.CoastM<40. && std::abs(delta)>.05) ++coast;
            if ((s.DownX || s.DownY) && i>0 && j>0 && i<Extent && j<Extent)
            {
                assert(tile.At(i+s.DownX,j+s.DownY).ElevationM<s.ElevationM);
                ++downhill;
            }
            lo=std::min(lo,s.ElevationM);
            hi=std::max(hi,s.ElevationM);
            change+=std::abs(delta);
            peak=std::max(peak,std::abs(delta));
            scree+=s.Substrate==Cover::Scree;
            if (s.Substrate==Cover::Alluvium)
            {
                assert(s.SedimentM>s.ScourM && s.SlopeRad<std::atan(.25) && s.AreaM2>=8);
                ++alluvium;
            }
            bedrock+=s.Substrate==Cover::Bedrock;
        }
        // Independently reconstruct each full-detail triangle centre.
        // This checks numerical collision input, not an Unreal sweep.
        Triangles(false,[&](int a,int b,int c)
        {
            const double x=(a%Side+b%Side+c%Side)/3.+key.X*Extent;
            const double y=(a/Side+b/Side+c/Side)/3.+key.Y*Extent;
            const double z=(tile.Sites[a].ElevationM+tile.Sites[b].ElevationM+tile.Sites[c].ElevationM)/3.;
            const auto hit=tile.Height(x,y);
            assert(hit && std::abs(*hit-z)<1.e-9);
        });
        std::printf("seed=%u xy=%d,%d key=%08x bounds=%.3f..%.3f mean_delta=%.3f max_delta=%.3f "
            "stable=%d bank=%d down=%d coast=%d scree=%d alluvium=%d bedrock=%d "
            "hydro_m3=%.3f talus_m3=%.3f residual_m3=%.3g input_B=%zu scratch_B=%zu tile_B=%zu\n",
            land.Field.Seed,key.X,key.Y,key.Hash(),lo,hi,change/tile.Sites.size(),peak,
            protectedCount,bank,downhill,coast,scree,alluvium,bedrock,cost.HydraulicM3,cost.ThermalM3,
            cost.BalanceErrorM3,data.capacity()*sizeof(Boundary),cost.ScratchBytes,cost.TileBytes);
        return tile;
    }
    void Store(const Tile& tile)
    {
        auto time=Clock::now();
        const auto packed=Pack(tile);
        pack.Values.push_back(ms(time));
        const auto& k=tile.Id;
        assert(packed.Bytes.size()==RasterBytes);
        const std::string name="Terra"+std::to_string(k.Base.Island.Seed)+"_x"+
            std::to_string(k.X+1)+"_y"+std::to_string(k.Y+1);
        const auto path=directory/(name+".r16");
        std::ofstream raw(path,std::ios::binary);
        raw.write(reinterpret_cast<const char*>(packed.Bytes.data()),RasterBytes);
        raw.close();
        assert(raw.good());
        files.push_back({k,packed.Hash,path});
        std::ofstream index(directory/"Manifest.txt",std::ios::app);
        index<<name<<" source="<<k.Base.Digest<<" authored="<<k.Base.Overlay<<" key="<<k.Hash()
             <<" hash="<<packed.Hash<<" origin_m="<<k.X*Extent<<","<<k.Y*Extent
             <<" step_m=1 zscale=100 width=127 seed="<<k.Base.Island.Seed
             <<" recipe=7 radius=512 relief=84 format="<<Format<<" forms="<<k.FormRevision
             <<" strength="<<k.Settings.Relief<<","<<k.Settings.Hydraulic<<","<<k.Settings.Thermal
             <<" repose="<<k.Settings.Repose<<" fixture_world=1,2,3,"<<k.Base.Island.Seed<<"\n";
        if (k.Base.Island.Seed==1166)
        {
            std::ofstream sections(directory/(name+".csv"));
            sections.precision(12);
            for (auto& s:tile.Sites)
                sections<<s.BaseM<<','<<s.ElevationM<<','<<s.SedimentM<<','<<s.AreaM2<<','<<s.Protected<<','<<int(s.Substrate)<<','<<s.ScourM<<'\n';
        }
    }
    void Replay()
    {
        // One incoming raster plus a two-tile handoff. Actual file reads,
        // no flush/eviction claim about the OS cache, no renderer or IO pool.
        Preview resident;
        for (int pass=0;pass<8;++pass)
        for (size_t i=0;i<files.size();++i)
        {
            const auto& f=files[pass%2?files.size()-1-i:i];
            auto time=Clock::now();
            Raster r{{},f.Hash};
            r.Bytes.resize(RasterBytes);
            std::ifstream in(f.Path,std::ios::binary);
            in.read(reinterpret_cast<char*>(r.Bytes.data()),RasterBytes);
            assert(in.good() && in.peek()==EOF);
            in.close();
            stream.Values.push_back(ms(time));
            time=Clock::now();
            Preview ready=Unpack(f.Id,r,pass%4>=2);
            stage.Values.push_back(ms(time));
            assert(!ready.Points.empty() && ready.Indices.size()==(pass%4>=2?8686:31752)*3);
            peakReady=std::max(peakReady,resident.Bytes()+ready.Bytes());
            resident=std::move(ready);
        }
        input.Print("boundary"); compute.Print("bake"); pack.Print("encode");
        stream.Print("cached_file_read"); stage.Print("verify_and_stage");
        std::printf("ready_peak_B=%zu queued_B=%zu remap_B=%zu\n",peakReady,RasterBytes,size_t(2*Side*Side));
    }
};

void Compare(const Tile& a,const Tile& b,bool vertical)
{
    auto h=Coast::Scramble(Format);
    for (int i=0;i<Side;++i)
    {
        const auto& u=vertical?a.At(i,Extent):a.At(Extent,i);
        const auto& v=vertical?b.At(i,0):b.At(0,i);
        assert(u==v && Encode(u.ElevationM)==Encode(v.ElevationM));
        h=Coast::Scramble(h^Coast::U32(std::lround(u.ElevationM*1.e4)));
    }
    std::printf("edge %d,%d to %d,%d signed_0.1mm=%08x\n",a.Id.X,a.Id.Y,b.Id.X,b.Id.Y,h);
}

struct Guid {Coast::U32 A,B,C,D; bool operator==(const Guid&) const=default;};
struct Probe
{
    struct { Guid World; int RecipeVersion; Coast::U32 TerrainDigest,Seed; int AuthoredRevision; float RadiusM,ReliefM; } RegionKey;
    enum class Kind { Dry, Channel };
    struct { Guid World; Kind Body=Kind::Dry; } Water;
    enum class Origin { Missing, Derived, ArtisticProxy };
    struct Value { double Number=0.; Origin Source=Origin::Missing; unsigned Revision=0; };
    Value SoilMoisture{},Exposure{},Drainage{},Sediment{};
    struct { double X,Y,Z; } LocalM;
};

void Original(Fixture& run,const TerraTest::Landscape& land,const Tile& candidate)
{
    auto key=candidate.Id;
    key.Settings={0.,0.,0.,.68};
    auto original=run.Make(land,key);
    Guid w{1,2,3,land.Field.Seed};
    Probe site{{w,7,land.Digest,land.Field.Seed,1,512.f,84.f},{w},{},{},{},{},{-24.,49.,land.Ground(-24.,49.)}};
    assert(Snapshot(site.RegionKey).Digest==key.Base.Digest);
    site.Exposure={.25,Probe::Origin::Derived,7};
    auto patch=EnrichDrySite(original,site);
    assert(patch && patch->Exposure.Number==.25 && patch->SoilMoisture.Revision==RegionalVersion);
    assert(patch->Sediment.Source==Probe::Origin::Missing && patch->Drainage.Number>=1.);
    site.Water.Body=Probe::Kind::Channel;
    assert(!EnrichDrySite(original,site));
    site.Water.Body=Probe::Kind::Dry;
    ++site.RegionKey.Seed;
    assert(!EnrichDrySite(original,site));
    --site.RegionKey.Seed;
    assert(OriginalSite(original,site) && !OriginalSite(candidate,site));
    ++site.RegionKey.AuthoredRevision;
    assert(!OriginalSite(original,site));
    --site.RegionKey.AuthoredRevision;
    site.Water.World.A++;
    assert(!OriginalSite(original,site));
    site.Water.World.A--;
    site.LocalM.Z+=.001;
    assert(!OriginalSite(original,site));
}
}

int main(int argc,char** argv)
{
    using namespace Terra;
    if (argc!=2) return 2;
    Fixture run(argv[1]);
    std::vector<Coast::U32> distinct;
    for (auto seed:{1166u,31u,109u})
    {
        TerraTest::Landscape land(seed);
        assert(land.River.Count>1 && land.Basin.Total>0);
        std::printf("source=%08x course=%d catchment_cells=%d\n",land.Digest,land.River.Count,land.Basin.Total);
        if (seed==1166) assert(land.Digest==0x84a44bd3u);
        auto a=run.Make(land,land.Id(-1,-1));
        auto b=run.Make(land,land.Id(0,-1));
        auto c=run.Make(land,land.Id(-1,0));
        auto d=run.Make(land,land.Id(0,0));
        Compare(a,b,false); Compare(a,c,true); Compare(c,d,false); Compare(b,d,true);
        for (auto tile:{&a,&b,&c,&d}) run.Store(*tile);
        // Generate in reverse order, tracking equality of all field data.
        for (auto tile:{&d,&c,&b,&a}) assert(run.Make(land,tile->Id).Sites==tile->Sites);
        assert(d.At(0,0).ElevationM>0. && d.At(0,0).Protected);
        for (int i=0;i<=Extent;++i)
        {
            assert(d.At(i,0).ElevationM==d.At(i,0).BaseM);
            if (i && d.At(i,0).ElevationM>0.) assert(std::abs(d.At(i,0).ElevationM-d.At(i-1,0).ElevationM)<.6);
        }
        auto code=Pack(c).Bytes;
        Coast::U32 h=0;
        // Compare the elevations themselves, independent of world ID.
        for (auto q:code) h=Coast::Scramble(h^q);
        assert(std::find(distinct.begin(),distinct.end(),h)==distinct.end());
        distinct.push_back(h);
        if (seed==1166)
        {
            assert(a.At(120,109).Protected && a.At(120,109).BaseM==land(-6,-17).FloorM);
            Original(run,land,c);
            auto e=run.Make(land,land.Id(0,1)),f=run.Make(land,land.Id(-1,1));
            Compare(d,e,true); Compare(c,f,true); Compare(f,e,false);
            run.Store(e); run.Store(f);
        }
    }
    run.Replay();
    std::puts("PASS regional bake, source locks, seams, reversal and streaming");
}
