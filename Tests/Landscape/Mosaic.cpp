#include "../../Source/UnwrittenLands/Landscape/ReefSites.h"
#include "../../Source/UnwrittenLands/Landscape/ReefClearance.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <set>

using namespace Mosaic;

static double check(unsigned seed)
{
    Coast::Field field{seed,512.,84.};
    std::vector<double> grid(257*257);
    for (int y=0;y<=256;++y)
    for (int x=0;x<=256;++x)
        grid[x+y*257]=Coast::TerrainHeight(field,7,(x-128)*4.,(y-128)*4.);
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
    std::set<Tree> trees;
    std::set<Herb> herbs;
    for (int j=-66;j<66;++j)
    for (int i=-66;i<66;++i)
    {
        double x=i*5.,y=j*5.,z=ground(x,y);
        if (z<=1.) continue;
        double cover=Unit(seed,i,j,811);
        auto p=Survey(field,x,y,z,(ground(x+1,y)-ground(x-1,y))*.5,
            (ground(x,y+1)-ground(x,y-1))*.5,ground(x+1,y)+ground(x-1,y)+ground(x,y+1)+ground(x,y-1)-4*z,
            i%9==0 ? 1. : 0.,cover);
        for (double v:{p.Stone,p.Soil,p.Wind,p.Water,p.Drainage,p.Warmth,p.Canopy,p.Meadow,p.Bog,p.Wood,p.Dune})
            assert(v>=0. && v<=1.);
        const auto species=Succession(field,i,j,x,y,p);
        assert(species==Succession(field,i,j,x,y,p));
        trees.insert(species);
        herbs.insert(Understory(p,1.-cover,i%9==0 ? 1. : 0.,Unit(seed,i,j,829)));
    }
    assert(trees.size()==5 && herbs.size()>=14);
    ReefSearch single,repeated;
    assert(!single.Advance(field,6,ground,96) && single.Finish().Count==0);
    assert(single.Advance(field,7,ground,96));
    for (int i=0;i<95;++i) assert(!repeated.Advance(field,7,ground,1));
    assert(repeated.Finish().Count==0 && repeated.Advance(field,7,ground,1));
    const auto a=single.Finish();
    assert(a==repeated.Finish() && a.Count>0 && a.Count<=4);
    const auto& best=a.Sites[0];
    for (int i=0;i<a.Count;++i)
    {
        const auto& r=a.Sites[i];
        assert(r.Arch==(i==0) && r.Key!=0 && r.ScaleThousandths>=770 && r.ScaleThousandths<=1180);
        for (int j=0;j<i;++j)
        {
            const auto& q=a.Sites[j];
            assert(q.Key!=r.Key && std::hypot(q.Xcm-r.Xcm,q.Ycm-r.Ycm)>=12800.);
        }
    }
    std::printf("trees=%zu herbs=%zu reefs=%d gate_cm=(%d,%d) scale=%d\n",
        trees.size(),herbs.size(),a.Count,best.Xcm,best.Ycm,best.ScaleThousandths);
    return best.Xcm;
}

int main()
{
    auto dry=[](double,double){return 4.;};
    Coast::Field f{4,512.,84.};
    assert(!SeaGate(f,100.,0.,0.,dry).Score);
    assert(!Reveal({110.,5.,0.,0.,0.,0.,1.},[](double x,double){return x>20 ? 23. : 0.;}));
    constexpr auto narrow=Opening(.77);
    static_assert(narrow.HalfWidthM>1.69 && narrow.TopM>4.92);
    constexpr double proxyDraft=(42.+2*76.)/(4*.49*1000.);
    assert(narrow.Fits(.64,2.,proxyDraft,.6,-.6,-2.4,.2));
    assert(!narrow.Fits(.64,2.,proxyDraft,.6,-.6,-.85,.2));
    assert(!narrow.Fits(.64,2.,proxyDraft,3.,-.6,-2.4,.2));
    assert(!narrow.Fits(1.52,2.,proxyDraft,.6,-.6,-2.4,.2));
    assert(!narrow.Fits(.64,2.,proxyDraft,.6,-.6,NAN,.2));
    const auto a=check(31),b=check(267),c=check(1922);
    assert(a!=b && b!=c && a==check(31));
}
