// Offline only on the full Terra branch. No live placement data.
#include "Boundary.h"
#include <cstdio>
#ifdef NDEBUG
#error Keep field validation enabled
#endif

int main()
{
    TerraTest::Landscape survey(1166);
    auto key=survey.Id(0,1);
    key.Settings.Relief=0.;
    Terra::BakeCost cost;
    const auto t=Terra::RegionalTile(key,survey,cost);
    assert(t.Valid() && survey.Digest==0x84a44bd3 && std::abs(cost.BalanceErrorM3)<1.e-8);
    std::printf("// NorthBake.cpp 84a44bd3 field %08x key %08x. Grid (10,142)..(18,154) m.\n",
        Terra::RegionalVersion,key.Hash());
    std::puts("// Lithology in the upper two bits. Low six encode net scour at 1 cm with bias 32.");
    int counts[3]={};
    for (int y=142;y<=154;++y)
    {
        for (int x=10;x<=18;++x)
        {
            const auto& v=t.At(x,y-126);
            assert(v.ChannelM && *v.ChannelM>150. && v.BaseM>60.);
            const unsigned type=unsigned(v.Geology);
            ++counts[type];
            const auto wear=unsigned(std::clamp(std::lround((v.ScourM-v.SedimentM)*100.)+32,0L,63L));
            std::printf("0x%02x,",type*64+wear);
        }
        std::puts("");
    }
    std::fprintf(stderr,"PASS quartzite=%d slate=%d sandstone=%d\n",counts[0],counts[1],counts[2]);
}
