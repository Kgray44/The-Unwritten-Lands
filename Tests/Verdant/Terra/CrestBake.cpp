// Emit the small immutable field window to stdout, outside play.
// Clipped measures are artistic controls, never physical heights.
#include "Boundary.h"
#include <cstdio>
#ifdef NDEBUG
#error Crest checks require assertions
#endif

int main()
{
    using namespace Terra;
    TerraTest::Landscape land(1166);
    assert(land.Digest==0x84a44bd3u);
    auto key=land.Id(0,-1);
    key.Settings={0.,1.,1.,.68};
    BakeCost cost;
    const auto tile=RegionalTile(key,land,cost);
    assert(tile.Valid() && std::abs(cost.BalanceErrorM3)<1.e-8);
    int rock[3]={};
    double scour=0.,talus=0.;
    std::printf("// Windward 84a44bd3, region %08x, key %08x, x=48..72, y=-112..-92, 1 m.\n",RegionalVersion,key.Hash());
    std::puts("// CrestBake.cpp packs rock, scour mm, talus mm, local contributing area m2.");
    auto byte=[](double metres){return unsigned(std::clamp(std::lround(metres*1000.),0L,255L));};
    for (int y=-112;y<=-92;++y)
    {
        for (int x=48;x<=72;++x)
        {
            const auto& p=tile.At(x,y+Extent);
            assert(p.ChannelM && *p.ChannelM>60. && p.BaseM>18.);
            ++rock[int(p.Geology)];
            scour+=p.ScourM;
            talus+=p.TalusM;
            const auto pixel=(unsigned(p.Geology)<<24)|(byte(p.ScourM)<<16)|
                (byte(p.TalusM)<<8)|unsigned(std::min(255,p.AreaM2));
            std::printf("0x%08xu,",pixel);
            if ((x-48)%5==4) std::puts("");
        }
    }
    assert(rock[0] && rock[1] && scour>0. && talus>0.);
    std::fprintf(stderr,"PASS quartzite=%d slate=%d sandstone=%d scour_sum_m=%.3f talus_sum_m=%.3f\n",
        rock[0],rock[1],rock[2],scour,talus);
}
