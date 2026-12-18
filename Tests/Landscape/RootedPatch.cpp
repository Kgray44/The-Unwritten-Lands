#include "RootedPatch.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <limits>
#include <iostream>

using namespace Mosaic;
struct Vec {double X,Y,Z;};

static void Study(const Coast::Field& f)
{
    const double pitch=f.Radius/128.;
    std::vector<double> grid(257*257);
    unsigned digest=Coast::Scramble(f.Seed^7u);
    for (int y=0;y<=256;++y)
    for (int x=0;x<=256;++x)
    {
        const double h=Coast::TerrainHeight(f,7,(x-128)*pitch,(y-128)*pitch);
        grid[x+y*257]=h;
        digest=Coast::Scramble(digest^unsigned(int(std::lround(h*100.))));
    }
    auto bed=[&](double x,double y)
    {
        x=x/pitch+128.; y=y/pitch+128.;
        if (x<0. || y<0. || x>=256 || y>=256) return -100.;
        const int k=int(x)+int(y)*257;
        const double u=x-int(x),v=y-int(y);
        return u+v<=1. ? grid[k]*(1.-u-v)+grid[k+1]*u+grid[k+257]*v :
            grid[k+258]*(u+v-1.)+grid[k+1]*(1.-v)+grid[k+257]*(1.-u);
    };
    std::vector<Vec> roots;
    Vec v{};
    while (std::cin>>v.X>>v.Y>>v.Z) roots.push_back(v);
    assert(!roots.empty());
    int total=0,previous=0,accepted=0,oldLoose=0,newLoose=0;
    double worst=-1.,oldWorst=-1.;
    int calls=0;
    for (int i=-144;i<144;++i)
    for (int j=-144;j<144;++j)
    {
        const double x=(i+Unit(f.Seed,i,j,985))*f.Radius/144.;
        const double y=(j+Unit(f.Seed,i,j,986))*f.Radius/144.;
        const double h=bed(x,y);
        if (h<1.25) continue;
        ++total;
        const double scale=.69+.59*Unit(f.Seed,i,j,927);
        const double height=scale*(.88+.28*Unit(f.Seed,i,j,929));
        const double yaw=Unit(f.Seed,i,j,928)*6.283185307;
        const double c=std::cos(yaw),s=std::sin(yaw);
        auto check=[&](double a,double b,double down)
        {
            // Same orthonormal axes as MakeFromZX(normal, bearing).
            const double q=1./std::hypot(1.,std::hypot(a,b));
            const Vec up{-a*q,-b*q,q};
            const double dot=up.X*c+up.Y*s,length=std::sqrt(1.-dot*dot);
            const Vec along{(c-up.X*dot)/length,(s-up.Y*dot)/length,-up.Z*dot/length};
            const Vec side{-up.Z*s/length,up.Z*c/length,(up.X*s-up.Y*c)/length};
            double gap=-10.;
            for (const Vec& r:roots)
            {
                const double u=r.X*scale*.01,v0=r.Y*scale*.01,w=r.Z*height*.01;
                const double g=bed(x+u*along.X+v0*side.X+w*up.X,y+u*along.Y+v0*side.Y+w*up.Y);
                gap=std::max(gap,h-down+u*along.Z+v0*side.Z+w*up.Z-g);
            }
            return gap;
        };
        const double a=bed(x+.24,y)-h,b=bed(x,y+.24)-h;
        const double dx=scale*.26*c,dy=scale*.26*s,rise=(a*dx+b*dy)/.24;
        if (a*a+b*b<=.022 && std::abs(bed(x+dx,y+dy)-h-rise)<=.038 &&
            std::abs(bed(x-dx,y-dy)-h+rise)<=.038)
        {
            ++previous;
            const double gap=check(a/.29,b/.29,.01);
            if (gap>0.) ++oldLoose;
            oldWorst=std::max(gap,oldWorst);
        }
        const auto fit=Seat(x,y,h,.30*scale,.61,.056*height,false,
            [&](double u,double v0){++calls;return bed(u,v0);});
        if (!fit) continue;
        ++accepted;
        const double gap=check(fit.East,fit.North,fit.Down);
        if (gap>0.) ++newLoose;
        worst=std::max(worst,gap);
    }
    std::printf("grid=%08x root_vertices=%zu candidates=%d previous=%d loose=%d max_mm=%.3f fitted=%d loose=%d max_mm=%.3f queries=%d\n",
        digest,roots.size(),total,previous,oldLoose,1000.*oldWorst,accepted,newLoose,1000.*worst,calls);
    assert(calls<=total*8 && accepted>.85*previous && !newLoose);
    // Low rosettes along the worn approach have less burial than tall
    // flowers. Test at the short height even for the deepest cluster.
    int shortCount=0,shortLoose=0,clearing=0,front=0;
    double shortWorst=-1.;
    for (int cell=0;cell<384;++cell)
    {
        const auto r=[&](int n){return Unit(f.Seed,cell,0,990+n);};
        const auto site=TurfSite(f.Seed,cell,bed);
        const double x=site.X,y=site.Y;
        const double previousX=(cell+r(0))*.48,previousY=(r(1)-.5)*4.5;
        if (site.Clearing)
            assert(cell>=352 && bed(previousX,previousY)<1.25 && std::hypot(x,y)<=5.2);
        else assert(x==previousX && y==previousY);
        if (site.H<1.25 || Coast::LandformAt(f,x,y,site.H).Sand>.35) continue;
        const double probability=(.25+.67*Ramp(-.52,.31,f.Noise(x,y,2.75,990)))*
                                  (.65+.52*Coast::PathCover(x,y));
        for (int k=0;k<4;++k)
        {
            const int n=3+5*k;
            const double u=x+(r(n)-.5)*1.45,v1=y+(r(n+1)-.5)*.93;
            const double h=bed(u,v1),scale=.58+.45*r(n+4);
            if (h<1.11 || !TurfClear(site,u,v1)) continue;
            const double z=scale*(.21+.43*Coast::PathCover(u,v1));
            const auto fit=Seat(u,v1,h,.30*scale,.34,.078*z,false,bed);
            if (!fit) continue;
            ++shortCount;
            if (site.Clearing)
            {
                assert(u*u+v1*v1>=1.8 && (u<=0. || std::abs(v1)>=2.72));
                ++clearing;
                if (u<0. && r(2)<=probability) ++front;
            }
            // Sample a disk covering the bases of all short leaves.
            // Full radius and half radius expose internal ridges.
            double gap=-1.;
            for (double radius:{.135,.27})
            for (int j=0;j<24;++j)
            {
                const double theta=6.283185307*j/24.;
                const double a=radius*scale*std::cos(theta),b=radius*scale*std::sin(theta);
                gap=std::max(gap,h-fit.Down+fit.East*a+fit.North*b-.078*z-bed(u+a,v1+b));
            }
            shortWorst=std::max(shortWorst,gap);
            if (gap>0.) ++shortLoose;
        }
    }
    std::printf("short_candidates=%d loose=%d max_mm=%.3f\n",shortCount,shortLoose,shortWorst*1000.);
    std::printf("reclaimed low turf=%d behind landing at full cover=%d\n",clearing,front);
    assert(shortCount>0 && !shortLoose && clearing<=128 && front>0);
    const auto dry=[](double,double){return 6.;};
    for (int i=352;i<384;++i) assert(!TurfSite(f.Seed,i,dry).Clearing);
}

int main(int argc,char** argv)
{
    const auto plane=[](double x,double y){return 3.+x*.33-y*.22;};
    const auto good=Seat(0.,0.,3.,.25,.61,.06,false,plane);
    assert(good && std::abs(good.East-.33)<1.e-6 && std::abs(good.North+.22)<1.e-6);
    const auto seam=[](double x,double y){return 3.-(x+y>.28 ? .15 : 0.);};
    const auto invalid=[](double,double){return std::numeric_limits<double>::quiet_NaN();};
    assert(!Seat(0.,0.,3.,.25,.61,.06,false,seam));
    assert(!Seat(0.,0.,3.,.25,.61,.06,false,invalid));
    assert(!Seat(0.,0.,3.,.25,.31,.06,false,plane));
    assert(!Seat(0.,0.,3.,0.,.61,.06,false,plane));
    Patch p{};
    p.Water=.74;
    assert(Margin(Herb::Bilberry,p,.6,.5)==Herb::Moss);
    assert(Margin(Herb::Oat,p,.4,.5)==Herb::Sorrel);
    for (auto stable:{Herb::Reed,Herb::Sedge,Herb::Lyme,Herb::Shale,Herb::Deadfall})
        assert(Margin(stable,p,.7,.4)==stable);
    if (argc==2) Study({unsigned(std::strtoul(argv[1],nullptr,10)),512.,84.});
}
