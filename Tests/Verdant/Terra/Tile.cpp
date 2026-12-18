#include "../../../Source/UnwrittenLands/Verdant/Terra/Erosion.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Levels.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <numeric>

namespace
{
using namespace Terra;
void CheckTopology(bool coarse)
{
    std::map<std::pair<int,int>,int> edges;
    int area=0,triangles=0;
    Triangles(coarse,[&](int a,int b,int c)
    {
        const int twice=(b/Side-a/Side)*(c%Side-a%Side)-(b%Side-a%Side)*(c/Side-a/Side);
        assert(twice>0);
        area+=twice;
        ++triangles;
        ++edges[std::minmax(a,b)]; ++edges[std::minmax(b,c)]; ++edges[std::minmax(c,a)];
    });
    int exterior=0;
    for (auto [pair,count]:edges)
    {
        auto [i,j]=pair;
        assert(i>=0 && j<Side*Side);
        if (count==2) continue;
        assert(count==1);
        assert((j-i==1 && (i/Side==0 || i/Side==Extent)) ||
               (j-i==Side && (i%Side==0 || i%Side==Extent)));
        ++exterior;
    }
    assert(exterior==4*Extent && area==2*Extent*Extent);
    std::printf("level=%d faces=%d perimeter_edges=%d\n",int(coarse),triangles,exterior);
}
void Load(const Tile& tile)
{
    auto packed=Pack(tile);
    assert(packed.Bytes.size()==RasterBytes);
    double worst=0.;
    for (bool coarse:{false,true})
    {
        auto mesh=Unpack(tile.Id,packed,coarse);
        assert(!mesh.Indices.empty());
        for (auto [index,height]:mesh.Points)
            worst=std::max(worst,std::abs(Decode(height)-tile.Sites[index].ElevationM));
    }
    assert(worst<=1./256.);
    auto bad=tile.Id;
    ++bad.Base.Overlay;
    assert(Unpack(bad,packed,true).Points.empty());
    packed.Bytes[165]^=1;
    assert(Unpack(tile.Id,packed,false).Points.empty());
    packed.Bytes.pop_back();
    assert(Unpack(tile.Id,packed,false).Points.empty());
    std::printf("round_trip_worst_mm=%.6f\n",1000.*worst);
}
}
int main()
{
    using namespace Terra;
    CheckTopology(false); CheckTopology(true);
    assert(!Encode(256.) && !Encode(-257.) && !Encode(NAN) && Encode(-256.)==0);
    Key key{{{1,2,3,4},{77,512.,84.},7,1234,1,1234},{},-1,0,1};
    BakeCost cost;
    auto plain=[](const auto&,int,int,const Boundary&){ return Form{}; };
    auto floor=[](int x,int y)
    {
        Boundary b{};
        b.Valid=b.Cleared=true;
        b.FloorM=100.-.03*x+.39*std::abs(y-62.)+2.8*Coast::Ramp(4.,6.,std::abs(x-2.));
        if (std::abs(x)<=3 && std::abs(y-25)<=5) {b.Cleared=false; b.FloorM+=.4;}
        return b;
    };
    assert(!Bake({},floor,plain,cost).Valid());
    auto invalid=key;
    invalid.Settings.Repose=NAN;
    assert(!Bake(invalid,floor,plain,cost).Valid());
    assert(!Bake(key,[](int,int){return Boundary{};},plain,cost).Valid());
    auto a=Bake(key,floor,plain,cost);
    assert(a.Valid() && cost.HydraulicM3>0 && cost.ThermalM3>0 && std::abs(cost.BalanceErrorM3)<1.e-8);
    const auto loose=std::accumulate(a.Sites.begin(),a.Sites.end(),0.,
        [](double t,const Sample& s){return t+s.SedimentM;});
    assert(loose>0.);
    auto next=key; next.X=0;
    auto b=Bake(next,floor,plain,cost);
    assert(b.Valid());
    int across=0;
    for (int j=0;j<Side;++j)
    {
        assert(a.At(Extent,j)==b.At(0,j));
        if (a.At(Extent,j).DownX==1) ++across;
    }
    assert(across>0);
    assert(a.At(Extent,25).Protected && a.At(Extent,25).ElevationM==floor(0,25).FloorM);
    assert(b.At(2,25).ElevationM==floor(2,25).FloorM);
    assert(!a.Height(.1,5.) && !a.Height(NAN,3.) && a.Height(0.,126.)==b.Height(0.,126.));
    assert(Bake(next,floor,plain,cost).Sites==b.Sites);
    assert(Bake(key,floor,plain,cost).Sites==a.Sites);
    Load(a);
    auto off=key;
    off.Settings.Hydraulic=off.Settings.Thermal=0.;
    const auto control=Bake(off,floor,plain,cost);
    assert(control.Id.Hash()!=a.Id.Hash() && cost.HydraulicM3==0. && cost.ThermalM3==0.);
    for (auto s:control.Sites) assert(s.ElevationM==s.BaseM && s.SedimentM==0.);
    // Uniform 25% grade. A constant interior flux should leave it unchanged.
    auto ramp=[](int x,int){ Boundary b{}; b.Valid=b.Cleared=true; b.FloorM=110.-.25*x; return b; };
    auto slope=Bake(key,ramp,plain,cost);
    auto probe=slope.At(68,57);
    assert(probe.DownX==1 && probe.DownY==0 && probe.AreaM2==9);
    assert(std::abs(probe.ElevationM-probe.BaseM)<1.e-10 && std::abs(*probe.AspectRad)<1.e-10);
    assert(std::abs(probe.SlopeRad-std::atan(.25))<1.e-10 && std::abs(probe.CurvaturePerM)<1.e-10);
    auto flat=Bake(key,[](int,int){ Boundary b{}; b.Valid=b.Cleared=true; b.FloorM=9.; return b; },plain,cost);
    assert(!flat.At(63,63).AspectRad && flat.At(63,63).AreaM2==1 && cost.HydraulicM3==0.);
    std::printf("PASS crossing=%d sediment_m3=%.3f scratch_B=%zu tile_B=%zu\n",across,loose,cost.ScratchBytes,cost.TileBytes);
}
