#include "Glade.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace Mosaic;

// Replay turf and nearby original trees on the v7 uncarved grid. Native
// boulder, channel and final bed exclusions still apply in the game.
static void Check(const Coast::Field& f)
{
    const double pitch=f.Radius/128.;
    std::vector<double> points(257*257);
    unsigned digest=Coast::Scramble(f.Seed^7u);
    for (int y=0;y<257;++y)
    for (int x=0;x<257;++x)
    {
        const double z=Coast::TerrainHeight(f,7,(x-128)*pitch,(y-128)*pitch);
        points[x+257*y]=z;
        digest=Coast::Scramble(digest^unsigned(int(std::lround(z*100.))));
    }
    const auto floor=[&](double x,double y){
        const double a=x/pitch+128.,b=y/pitch+128.;
        if (a<0 || a>=256 || b<0 || b>=256) return -100.;
        const double u=a-int(a),v=b-int(b);
        const int k=int(a)+int(b)*257;
        return u+v<=1. ? points[k]*(1.-u-v)+points[k+1]*u+points[k+257]*v :
            points[k+258]*(u+v-1.)+points[k+1]*(1.-v)+points[k+257]*(1.-u);
    };
    struct Trunk {double X,Y;};
    std::vector<Trunk> trees;
    for (int j=-5;j<=4;++j)
    for (int i=-6;i<=54;++i)
    {
        const auto r=[&](int k){return Unit(f.Seed,i,j,16+k);};
        const double x=(i+.12+.76*r(0))*3.65,y=(j+.12+.76*r(1))*3.65;
        const double z=floor(x,y);
        if (z<4.2 || std::hypot(x,y)<6. || (x>0 && std::abs(y)<3.)) continue;
        const int k=int(x/pitch+128.)+257*int(y/pitch+128.);
        const double g=std::max(std::abs(points[k+1]-points[k]),std::abs(points[k+257]-points[k]))/pitch;
        const auto habitat=Coast::HabitatAt(f,x,y,z,g);
        if (g<=.58 && r(2)<=.64*(.014+.16*(1.-habitat.Meadow)+1.26*habitat.Woods)) trees.push_back({x,y});
    }
    int total=0,accent=0,nearby=0,shade=0,loose=0,counts[3]={};
    for (int i=0;i<384;++i)
    {
        const auto r=[&](int k){return Unit(f.Seed,i,0,990+k);};
        const auto site=TurfSite(f.Seed,i,floor);
        const double x=site.X,y=site.Y;
        if (site.H<1.25 || Coast::LandformAt(f,x,y,site.H).Sand>.35) continue;
        const double pocket=Ramp(-.52,.31,f.Noise(x,y,2.75,990));
        if (r(2)>(.25+.67*pocket)*(.65+.52*Coast::PathCover(x,y))) continue;
        int tall=0;
        for (int k=0;k<4;++k)
        {
            const int n=3+k*5;
            const double u=x+(r(n)-.5)*1.45,v=y+(r(n+1)-.5)*.93,h=floor(u,v);
            if (h<1.11 || !TurfClear(site,u,v)) continue;
            double crowns=0.,gap=999.;
            for (const auto& t:trees)
            {
                const double d=std::hypot(t.X-u,t.Y-v);
                gap=std::min(gap,d);
                crowns+=.56*(1.-Ramp(1.,6.6,d));
            }
            if (gap<.68) continue;
            const auto g=GladeEdge(f,u,v,h,Sat(crowns),k,r(n+2),r(24+k));
            const double scale=.58+.45*r(n+4),height=g.Height*scale;
            const auto seat=Seat(u,v,h,.30*scale,.34,(g.Tall ? .056 : .078)*height,g.Kind==Herb::Litter,floor);
            if (!seat) continue;
            ++total;
            if (!g.Tall) { if (crowns>=.60) ++shade; continue; }
            ++tall;
            ++accent;
            nearby+=std::hypot(u,v)<20.;
            ++counts[g.Kind==Herb::Yarrow ? 0 : g.Kind==Herb::Fireweed ? 1 : 2];
            assert(g.Kind==Herb::Oat || g.Kind==Herb::Yarrow || g.Kind==Herb::Fireweed);
            assert(g.Height<=1. && crowns<.60 && k>=2 && std::hypot(u,v)>=3.);
            assert(u<0. || std::abs(v)>=1.45);
            // Enclose both flower palettes' bases at the shallowest depth.
            for (double radius:{.11,.245})
            for (int j=0;j<48;++j)
            {
                const double theta=6.283185307*j/48.;
                const double a=radius*scale*std::cos(theta),b=radius*scale*std::sin(theta);
                if (h-seat.Down+a*seat.East+b*seat.North-.066*height>floor(u+a,v+b)) ++loose;
            }
        }
        assert(tall<=2);
    }
    std::printf("digest=%08x short sites=%d accents=%d yarrow=%d fireweed=%d oats=%d under20m=%d deep shade kept=%d exposed=%d\n",
        digest,total,accent,counts[0],counts[1],counts[2],nearby,shade,loose);
    assert(!loose && total>0 && accent*2<=total);
    if (digest==0x84a44bd3u) assert(nearby>0 && counts[0] && counts[1]);
}

int main(int argc,char** argv)
{
    if (argc==2) Check({unsigned(std::strtoul(argv[1],nullptr,10)),512.,84.});
    else for (auto seed:{31u,416u,902u,1862u,480u}) Check({seed,512.,84.});
}
