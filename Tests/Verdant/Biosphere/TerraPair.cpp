// T2 joint dependency fixture. Use the exact Terra revision in the return.
#include "Verdant/Terra/Erosion.h"
#include "Verdant/Biosphere/TerraSites.h"
#include "Verdant/Biosphere/Understory.h"
#include "Wildlife/WildGeography.h"
#include <cassert>
#include <cstdio>

using namespace Verdant::Biosphere;

struct Pair
{
    Terra::Key Expected;
    const Terra::Tile& West;
    const Terra::Tile& East;
    const Terra::Tile& At(double x) const {return x<0. ? West : East;}
    Site Read(double x,double y) const {return FromTerra(At(x),x,y,.52);}
    double Ground(double x,double y) const {return At(x).Height(x,y).value_or(NAN);}
    bool Covers(const Request& r) const
    {
        auto west=Expected;
        --west.X;
        return r.Uses(Expected.Base.Island) && r.Recipe==Expected.Base.Recipe &&
            Wilds::CurrentLand(west,West) && Wilds::CurrentLand(Expected,East);
    }
    bool Current() const {return true;}
    std::optional<bool> Removed(Key) const {return false;}
    std::optional<bool> Clear(double x,double y,double r) const
    {
        // Include every vertex of every one-metre cell the root can touch.
        for (int j=int(std::floor(y-r));j<=int(std::ceil(y+r));++j)
        for (int i=int(std::floor(x-r));i<=int(std::ceil(x+r));++i)
        {
            auto& tile=At(i);
            const int u=i-tile.Id.X*Terra::Extent;
            if (!tile.Valid() || u<0 || u>=Terra::Side || j<0 || j>=Terra::Side) return {};
            if (tile.At(u,j).Protected) return false;
        }
        return true;
    }
};

int main()
{
    // Geographic fields and erosion are Terra's. Only the boundary inputs,
    // permissions and crowns are synthetic. Same transect on both sides.
    Terra::Key key{{{4,2,6,1},{1166,512.,84.},7,0x84a44bd3u,1,13},{},-1,0,1};
    auto floor=[](int x,int y){
        Terra::Boundary b;
        b.FloorM=32.+.08*x+.11*std::abs(y-64.)+.38*std::sin(.18*x);
        b.Valid=true;
        b.Cleared=std::hypot(x-3.,y-46.)>2.1;
        b.CoastM=150.;
        b.ChannelM=std::abs(y-90.);
        b.WaterM=b.ChannelM;
        return b;
    };
    auto plain=[](const auto&,int,int,const Terra::Boundary&){return Terra::Form{};};
    Terra::BakeCost work;
    auto west=Terra::Bake(key,floor,plain,work);
    key.X=0;
    auto east=Terra::Bake(key,floor,plain,work);
    assert(west.Valid() && east.Valid());
    for (int n=0;n<=252;++n)
    {
        const auto a=FromTerra(west,0.,n*.5,.52),b=FromTerra(east,0.,n*.5,.52);
        assert(a.Valid() && b.Valid() && a.Origin==Source::Geographic);
        assert(a.Z==b.Z && a.Sun==b.Sun && a.Bank==b.Bank && a.Patch.Water==b.Patch.Water &&
            a.Patch.Stone==b.Patch.Stone && a.Patch.Drainage==b.Patch.Drainage);
    }
    const Pair pair{key,west,east};
    Tile refused;
    ++east.Id.Base.Overlay;
    assert(Prepare({key.Base.Island,7,-1,3,1,1},pair,refused)==Status::Incomplete);
    assert(!refused.Count && !refused.Mix.Revision);
    --east.Id.Base.Overlay;
    int roots=0,habitats=0;
    for (int j=3;j<6;++j)
    {
        Tile left,right;
        assert(Prepare({key.Base.Island,7,-1,j,1,1},pair,left)==Status::Ready);
        assert(Prepare({key.Base.Island,7,0,j,1,1},pair,right)==Status::Ready);
        for (int side:{-1,0})
        {
            const Request request{key.Base.Island,7,side,j,1,1};
            const auto& planting=side ? left : right;
            auto read=[&](double x,double y){
                const auto site=pair.Read(x,y);
                return std::pair{site,CommunityAt(key.Base.Island,x,y,site)};
            };
            const double u=side ? -.5 : .5,v=j*12.+6.;
            const auto& terrain=pair.At(u);
            const auto q=Wilds::GeographicGlade(terrain.Id,terrain,u,v,request,planting.Mix,read);
            assert(q && q->Score>=0. && q->Score<=1.);
            ++habitats;
            auto stale=terrain.Id;
            ++stale.Base.Overlay;
            assert(!Wilds::GeographicGlade(stale,terrain,u,v,request,planting.Mix,read));
            assert(!Wilds::GeographicGlade(terrain.Id,terrain,u,v,request,{},read));
        }
        for (auto& a:left.Plants())
            for (auto& b:right.Plants()) assert(!Overlap(a,b));
        for (auto* tile:{&left,&right})
            for (auto& p:tile->Plants())
            {
                assert(*pair.Clear(p.X,p.Y,p.Pad));
                assert(pair.Ground(p.X,p.Y)-p.Z>0.);
                ++roots;
            }
    }
    assert(roots>0 && !*pair.Clear(3.,46.,.5));
    east.Sites[46*Terra::Side+3].ChannelM.reset();
    assert(!pair.Read(3.,46.).Valid());
    std::printf("PASS terra_seam=253 roots=%d habitats=%d\n",roots,habitats);
}
