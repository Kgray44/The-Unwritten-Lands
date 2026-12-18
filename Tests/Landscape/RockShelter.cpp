#include "../../Tools/Landscape/RockShelter.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace Mosaic;

int main(int argc,char** argv)
{
    auto shelf=[](double x,double){return 3.5+std::max(0.,-x-1.25)*1.5;};
    const auto fit=InspectShelf(shelf,1.8,.93,.4);
    assert(fit.Merit>.5 && fit.Space==3.1 && fit.Rise>4.);
    auto deep=[](double x,double){return 3.5+std::max(0.,-x-1.25);};
    assert(!InspectShelf(deep,1.8,.93,.4).Merit);
    assert(InspectShelf(deep,1.8,.93,.4,5.5).Merit>.4);
    assert(!InspectShelf(deep,1.8,.93,.4,7.).Merit);
    assert(!InspectShelf(shelf,4.,.93,.4).Merit);
    assert(!InspectShelf(shelf,1.8,.1,.4).Merit);
    assert(!InspectShelf([](double,double){return 4.;},1.8,.93,.4).Merit);
    auto reject=[&](double u,double v,double value)
    {
        auto height=[&](double x,double y){return std::hypot(x-u,y-v)<.12 ? value : shelf(x,y);};
        assert(!InspectShelf(height,1.8,.93,.4).Merit);
    };
    reject(5.,0.,.23);
    reject(-4.5,2.6,5.);
    reject(0.,0.,NAN);
    reject(0.,-2.3,-100.);
    reject(2.,1.2,4.5);
    for (double backing:{4.5,5.5})
    for (unsigned p=0;p<(argc==2 ? 1u : 5u);++p)
    {
        const unsigned seed=argc==2 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 31+97*p;
        Coast::Field f{seed,512.,84.};
        std::vector<double> grid(257*257);
        for (int y=0;y<=256;++y)
        for (int x=0;x<=256;++x)
            grid[x+y*257]=Coast::TerrainHeight(f,7,(x-128)*4.,(y-128)*4.);
        auto ground=[&](double x,double y)
        {
            x=x/4.+128;
            y=y/4.+128;
            if (x<8. || y<8. || x>=248. || y>=248.) return -100.;
            int k=int(x)+int(y)*257;
            double u=x-int(x),v=y-int(y);
            return u+v<=1. ? grid[k]*(1.-u-v)+grid[k+1]*u+grid[k+257]*v
                            : grid[k+258]*(u+v-1.)+grid[k+1]*(1.-v)+grid[k+257]*(1.-u);
        };
        Refuge best;
        int pass=0;
        // Steep downhill contacts at original cell corners. Extend away from
        // the face to find a dry approach, with one route per cell corner.
        for (int i=-114;i<=114;++i)
        for (int j=-114;j<=114;++j)
        {
            const double x=4.*i,y=4.*j,z=ground(x,y);
            if (z<1.7 || z>25.) continue;
            const double a=ground(x-3.,y)-ground(x+3.,y),b=ground(x,y-3.)-ground(x,y+3.);
            const double mag=std::hypot(a,b);
            if (mag<3.) continue;
            const auto geology=Coast::LandformV3::ExposureAt(f,x,y);
            for (double offset=-.5;offset<6.;offset+=.25)
            {
                bool found=false;
                for (double sweep:{0.,-.18,.18,-.36,.36})
                {
                    const double c=std::cos(sweep),s=std::sin(sweep);
                    auto surface=[&](double u,double v)
                    {
                        const double along=offset+c*u-s*v,across=s*u+c*v;
                        return ground(x+(a*along-b*across)/mag,y+(b*along+a*across)/mag);
                    };
                    const auto r=InspectShelf(surface,1.8,geology.Rock,geology.Reach,backing);
                    if (r.Merit>best.Merit) best=r;
                    if (r.Merit) found=true;
                }
                if (found) { ++pass; break; }
            }
        }
        std::printf("backing_m=%.1f field=%u fits=%d best=%.3f height=%.2f rise=%.2f\n",backing,p+1,pass,best.Merit,best.Space,best.Rise);
    }
}
