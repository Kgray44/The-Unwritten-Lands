#include "../../Source/UnwrittenLands/Landscape/Scarp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc,char** argv)
{
    Coast::Field f{argc==2 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 31u,512.,84.};
    const auto flat=[](double,double){return 17.;};
    const auto plane=[](double x,double y){return 17.+x-.3*y;};
    const auto ledge=[](double x,double y){return 17.+x-.3*y-(x<-.3 ? 5. : 0.);};
    int valid=0;
    for (int i=0;i<70;++i)
    {
        assert(!Mosaic::Bedding(f,i,0,0.,0.,flat).Width);
        assert(!Mosaic::Bedding(f,i,0,0.,0.,ledge).Width);
        const auto g=Mosaic::Bedding(f,i,0,0.,0.,plane);
        if (g.Width)
        {
            assert(std::abs(g.RiseX-1.)<1e-6 && std::abs(g.RiseY+.3)<1e-6);
            ++valid;
        }
    }
    assert(valid>10);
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
    int placed=0,left=0,close=0,slopes=0;
    for (int i=0;i<20736 && placed<1200;++i)
    {
        const int k=i*149%20736;
        const int a=k%144-72,b=k/144-72;
        for (int pass=0;pass<4;++pass)
        {
            const int u=2*a+pass%2,v=2*b+pass/2;
            const double x=(u+Coast::Unit(f.Seed,u,v,985))*512./144.;
            const double y=(v+Coast::Unit(f.Seed,u,v,986))*512./144.;
            const double z=ground(x,y);
            const bool near=x>0. && x<180. && y<0. && -y<x+10.;
            if (z>2. && near && std::hypot(ground(x+.25,y)-z,ground(x,y+.25)-z)>.71*.25) ++slopes;
            if (Mosaic::Bedding(f,u,v,x,y,ground).Width)
            {
                ++placed;
                if (near) ++left;
                if (near && x<100.) ++close;
            }
        }
    }
    assert(placed>0);
    std::printf("scarp=%d left=%d left_close=%d steep_left_candidates=%d\n",placed,left,close,slopes);
}
