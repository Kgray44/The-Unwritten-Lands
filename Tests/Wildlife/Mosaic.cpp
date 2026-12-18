// Build with Landscape's Mosaic.h and common terrain headers on one source root.
#include "../../Source/UnwrittenLands/Wildlife/WildMosaic.h"
#include "../../Source/UnwrittenLands/CoastRill.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Wilds;
    std::array<int,Count> suitable{};
    int samples=0;
    for (unsigned seed:{1166u,37u,211u})
    {
        const Coast::Field f{seed,512.,84.};
        const auto bed=[&](double x,double y) {return Coast::TerrainHeight(f,7,x,y);};
        for (int i=-14;i<=14;++i)
        for (int j=-14;j<=14;++j)
        {
            const double x=8.*i,y=8.*j;
            const auto z=bed(x,y);
            if (z<1.25) continue;
            const double e=bed(x+1.,y),w=bed(x-1.,y),n=bed(x,y+1.),s=bed(x,y-1.);
            const auto h=Coast::HabitatAt(f,x,y,z,std::hypot(e-w,n-s)*.5);
            // Bank distance and mature canopy are controlled inputs to this
            // comparison. Do not infer new stream geometry from these values.
            const auto p=Mosaic::Survey(f,x,y,z,(e-w)*.5,(n-s)*.5,e+w+n+s-4.*z,0.,h.Woods);
            ++samples;
            for (Species kind:{Thrush,Copper,Lantern,Rabbit,Squirrel,Raccoon,Deer,Horse})
            {
                const auto rest=HabitatTrial(kind,p,0.,0.);
                assert(rest && *rest>=0. && *rest<=1.);
                assert(rest==HabitatTrial(kind,p,0.,0.));
                assert(*HabitatTrial(kind,p,0.,1.)<=*rest);
                if (*rest>.02) ++suitable[kind];
            }
            assert(!HabitatTrial(Trout,p,1.,0.) && !HabitatTrial(Gull,p,1.,0.));
            assert(!HabitatTrial(Deer,p,0.,std::numeric_limits<double>::quiet_NaN()));
            auto pond=p;
            pond.Water=pond.Bog=0.;
            assert(*HabitatTrial(Lantern,pond,0.,0.)==0.);
        }
    }
    for (Species kind:{Thrush,Copper,Lantern,Rabbit,Squirrel,Raccoon,Deer,Horse})
    {
        std::printf("%s %d\n",Catalogue[kind].Name,suitable[kind]);
        assert(suitable[kind]>0 && suitable[kind]<samples);
    }
    std::printf("PASS %d dry samples, eight niches, disturbance, no invented water columns\n",samples);
}
