#include "../Source/UnwrittenLands/Habitat.h"
#include <cassert>
#include <cstdio>

int main()
{
    for (unsigned seed : {31u,109u,9124u,70278899u})
    {
        Coast::Field f{seed,512.,84.};
        int forest=0,meadow=0,open=0,beach=0;
        for(int i=-430;i<430;i+=4)
        for(int j=-430;j<430;j+=4)
        {
            const double z=f.Height(i,j);
            if(z<=0.) continue;
            const double grade=std::max(std::abs(f.Height(i+4,j)-z),std::abs(f.Height(i,j+4)-z))*.25;
            auto h=Coast::HabitatAt(f,i,j,z,grade);
            assert(h.Woods>=0 && h.Woods<=1 && h.Meadow>=0 && h.Meadow<=1 && h.Height>0);
            assert(h.Woods*h.Meadow<.08);
            if(z<=1.) { ++beach; assert(h.Cover==0 && h.Woods==0); }
            else if(h.Woods>.76) ++forest;
            else if(h.Meadow>.6) ++meadow;
            else if(h.Cover>.32) ++open;
        }
        std::printf("seed=%u forest=%d meadow=%d open=%d beach=%d\n",seed,forest,meadow,open,beach);
        assert(forest>200 && meadow>200 && open>200 && beach>100);
    }
}
