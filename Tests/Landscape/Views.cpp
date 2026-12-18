// Design survey. Original walkable grid before the refined bed, trees,
// collision detail and player motion. Never treated as a navigation test.
#include "../../Source/UnwrittenLands/Landscape/Mosaic.h"
#include "../../Source/UnwrittenLands/CoastRill.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <queue>
#include <vector>

namespace
{
using namespace Mosaic;
constexpr int Width=257, Center=128*(1+Width);
constexpr int Directions[]={1,-1,Width,-Width};
constexpr const char* Names[]={"Upland","Grove","Gorge","Glade","Strand","Cliffs","Crest"};
constexpr int Regions=7;
struct Node
{
    double Z=0., River=0., Shade=0.;
    int Steps=-1;
};
struct View
{
    int Cell=0;
    double Merit=0., Access=0., Layers=0., Silhouette=0., Sea=0.;
};

static std::array<View,Regions> SurveyIsland(unsigned seed,int version,double radius,double relief)
{
    const Coast::Field field{seed,radius,relief};
    const double pitch=radius/128.;
    std::vector<Node> grid(Width*Width);
    for (int k=0;k<Width*Width;++k)
    {
        const double x=(k%Width-128)*pitch,y=(k/Width-128)*pitch;
        auto& p=grid[k];
        p.Z=Coast::TerrainHeight(field,version,x,y);
        p.Shade=Coast::HabitatAt(field,x,y,p.Z,0.).Woods;
    }
    const auto height=[&](int k){return grid[k].Z*100.;};
    Coast::Rill channel;
    channel.Build(field,Coast::TraceCreek(field,version,true,height),height,version>=4,version>=5,
                  Coast::HasJoinedBed(version));
    for (int j=0;j<channel.Count;++j)
    {
        const auto& station=channel.Path[j];
        const int x=int(std::round(station.X/pitch))+128,y=int(std::round(station.Y/pitch))+128;
        const int range=int(std::ceil(14./pitch));
        for (int v=std::max(0,y-range);v<=std::min(256,y+range);++v)
        for (int u=std::max(0,x-range);u<=std::min(256,x+range);++u)
        {
            auto& cell=grid[u+v*Width];
            const double d=std::hypot((u-128)*pitch-station.X,(v-128)*pitch-station.Y);
            cell.River=std::max(cell.River,1.-Ramp(channel.Width[j],14.,d));
        }
    }
    assert(grid[Center].Z>2.);
    std::queue<int> fringe;
    fringe.push(Center);
    grid[Center].Steps=0;
    while (!fringe.empty())
    {
        const int k=fringe.front();
        fringe.pop();
        for (int move:Directions)
        {
            const int next=k+move;
            if (next%Width<8 || next%Width>=248 || next/Width<8 || next/Width>=248) continue;
            auto& n=grid[next];
            if (n.Steps!=-1 || n.Z<.88 || n.River>.989 || std::abs(n.Z-grid[k].Z)>pitch*.65) continue;
            n.Steps=grid[k].Steps+1;
            fringe.push(next);
        }
    }

    auto viewAt=[&](int k)
    {
        const auto& node=grid[k];
        const double eye=node.Z+1.6;
        double depth=0.,sea=0.,profile=0.,previous=0.;
        constexpr int Rays=16;
        for (int j=0;j<Rays;++j)
        {
            const double a=j*6.283185307179586/Rays;
            double horizon=-1.e6, layers=0.;
            bool blue=false;
            for (int steps:{2,4,7,11,17,26,38,54,77,106})
            {
                const int x=k%Width+int(std::round(std::cos(a)*steps));
                const int y=k/Width+int(std::round(std::sin(a)*steps));
                if (x<8 || x>=248 || y<8 || y>=248) break;
                const auto& p=grid[x+y*Width];
                const double slope=(std::max(0.,p.Z)+6.*p.Shade-eye)/(steps*pitch);
                if (slope>horizon+.004)
                {
                    ++layers;
                    if (p.Z<0.) blue=true;
                }
                horizon=std::max(horizon,slope);
            }
            if (blue) ++sea;
            depth+=Ramp(1.,5.,layers);
            const double angle=std::atan(horizon);
            if (j) profile+=Ramp(.025,.39,std::abs(angle-previous));
            previous=angle;
        }
        return View{k,0.,node.Steps*pitch,depth/Rays,profile/(Rays-1),sea/Rays};
    };

    std::array<View,Regions> best{};
    for (int y=9;y<247;y+=2)
    for (int x=9;x<247;x+=2)
    {
        const int k=x+y*Width;
        const auto& n=grid[k];
        if (n.Steps<3) continue;
        const auto p=Survey(field,(x-128)*pitch,(y-128)*pitch,n.Z,
            (grid[k+1].Z-grid[k-1].Z)/(2.*pitch),(grid[k+Width].Z-grid[k-Width].Z)/(2.*pitch),
            (grid[k+1].Z+grid[k-1].Z+grid[k+Width].Z+grid[k-Width].Z-4.*n.Z)/pitch,
            n.River,n.Shade);
        if (p.Grade>.53) continue;
        const auto view=viewAt(k);
        const double region[]={p.Meadow*Ramp(.18,.51,n.Z/relief),p.Wood,
            p.Gully*(.66+.34*p.Stone),p.Glade*(1.-p.Wind),
            p.Strand*(.54+.46*view.Sea),p.Bluff*(.47+.53*view.Sea),p.Fell*Ramp(-.11,.28,p.Crest)};
        for (int j=0;j<Regions;++j)
        {
            const double merit=region[j]*(.33+.26*view.Layers+.29*view.Silhouette+.12*view.Sea);
            if (merit>best[j].Merit)
            {
                best[j]=view;
                best[j].Merit=merit;
            }
        }
    }
    return best;
}
}

int main(int argc,char** argv)
{
    const bool local=argc==2;
    int different=0;
    std::array<View,Regions> previous{};
    for (unsigned pass=0;pass<(local ? 1u : 4u);++pass)
    {
        const unsigned seed=local ? unsigned(std::strtoul(argv[1],nullptr,10)) : 31u+97u*pass;
        const auto sites=SurveyIsland(seed,7,512.,84.);
        const auto repeat=SurveyIsland(seed,7,512.,84.);
        int viable=0;
        std::printf("survey %u",pass+1);
        for (int j=0;j<Regions;++j)
        {
            const auto& v=sites[j];
            assert(v.Merit==repeat[j].Merit && v.Cell==repeat[j].Cell);
            if (v.Merit<.02) continue;
            ++viable;
            if (pass && v.Cell!=previous[j].Cell) ++different;
            assert(v.Access>0. && v.Sea>=0. && v.Sea<=1. && v.Layers>=0. && v.Layers<=1.);
            std::printf(" %s=%.2f/%.0fm",Names[j],v.Merit,v.Access);
        }
        std::puts("");
        if (!local) assert(viable>=3);
        previous=sites;
    }
    if (!local) assert(different>5);
}
