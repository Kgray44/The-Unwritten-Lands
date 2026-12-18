#include "Boundary.h"
#include <cassert>
#include <cstdio>

// Compare exact quarter-metre dry and wet bed nodes against a hypothetical
// replacement and against applying only a residual to that same node.
// These are local samples from the fitted Rill, never live WaterQuery.
int main()
{
    using namespace Terra;
    for (auto seed:{1166u,31u,109u})
    {
        TerraTest::Landscape land(seed);
        BakeCost stats;
        std::array<Tile,4> tiles;
        for (int i=0;i<4;++i)
        {
            auto& tile=tiles[i];
            tile=RegionalTile(land.Id(i%2-1,i/2-1),land,stats);
            assert(tile.Valid());
            assert(!tile.OffsetM(200.,0.) && !tile.OffsetM(0.,NAN));
            for (const auto& s:tile.Sites)
                if (s.Protected) assert(s.BaseM==s.ElevationM);
        }
        auto at=[&](double x,double y)->const Tile&{return tiles[(x>=0.)+2*(y>=0.)];};
        int wet=0,dry=0,far=0,missed=0;
        double maxError=0.,maxResidual=0.;
        assert(land.River.Pitch==.25);
        for (int k=2;k<land.River.Count-3;++k)
        {
            const auto& p=land.River.Path[k];
            if (p.Z<1.5) continue; // exclude the extended mouth
            const auto& a=land.River.Path[k-1];
            const double dx=p.X-a.X,dy=p.Y-a.Y,len=std::hypot(dx,dy);
            for (int i=-20;i<=20;++i)
            {
                const double x=.25*std::round(4.*p.X-i*dy/len);
                const double y=.25*std::round(4.*p.Y+i*dx/len);
                if (std::abs(x)>126. || std::abs(y)>126.) { ++far; continue; }
                const auto v=land.River.Vertex(land.Field,x,y,land.Ground(x,y));
                const auto& tile=at(x,y);
                auto preview=tile.Height(x,y),offset=tile.OffsetM(x,y);
                assert(preview && offset);
                const double error=std::abs(*preview-v.Bed);
                missed+=error>.01;
                maxError=std::max(maxError,error);
                maxResidual=std::max(maxResidual,std::abs(v.Bed+*offset-v.Bed));
                assert(*offset==0.);
                if (v.Depth>0.) ++wet;
                else ++dry;
            }
        }
        assert(wet && dry && missed && maxError>.01 && maxResidual==0.);
        // Preserve the established fractional ford and structure footprint.
        for (const auto& p: {std::array<double,2>{-5.84,-16.98},{-6.14,-16.93},
                            {-9.47,-16.4},{-17.1,42.25},{-31.95,54.87},{56.12,-84.79}})
            assert(at(p[0],p[1]).OffsetM(p[0],p[1])==0.);
        // Reject a trivial globally disabled proposal.
        double largest=0.;
        for (int y=32;y<120;++y)
        for (int x=-120;x<0;++x)
            largest=std::max(largest,std::abs(*at(x,y).OffsetM(x+.3,y+.6)));
        assert(largest>1.);
        std::printf("PASS seed=%u wet=%d dry=%d outside=%d raw_over_cm=%d raw_max_m=%.6f "
            "residual_max_m=%.6f upland_max_m=%.3f\n",seed,wet,dry,far,missed,maxError,maxResidual,largest);
    }
}
