#pragma once
#include "WindwardFixture.h"
#include <algorithm>
#include <cstdio>
namespace RouteTest
{
using namespace Verdant::Biosphere;
// Match Core's Valley.py station interpolation. Test root pivots
// only at 83 degrees horizontal FOV, assuming a 16:9 frame.
// This excludes frustum misses. It does not prove visibility through terrain.
struct Station
{
    struct Point { double X,Y,H; };
    Point Start,End,Aim;
    int Check(const Fixture& f,std::span<const Plant> plants) const
    {
        const auto height=[&](Point p){return f.Ground(p.X,p.Y)+p.H;};
        const double z=height(Start),rise=height(End)-z,focus=height(Aim);
        int frames=0;
        std::array<int,13> counts{};
        for (int step=0;step<=96;step+=8)
        {
            const double t=1.-std::abs(48-step)/48.;
            const double x=Start.X+(End.X-Start.X)*t,y=Start.Y+(End.Y-Start.Y)*t,h=z+rise*t;
            const double ax=Aim.X-x,ay=Aim.Y-y,az=focus-h;
            const double d=std::hypot(ax,ay),length=std::hypot(d,az);
            int inFrame=0;
            for (const Plant& p:plants)
            {
                const double a=p.X-x,b=p.Y-y,c=p.Z-h;
                const double forward=(a*ax+b*ay+c*az)/length;
                const double right=(b*ax-a*ay)/d;
                const double up=(c*d-(a*ax+b*ay)*az/d)/length;
                const double w=forward*std::tan(41.5*3.141592653589793/180.);
                if (std::abs(right)<w && std::abs(up)<w*9./16.) ++inFrame;
            }
            counts[step/8]=inFrame;
            if (inFrame) ++frames;
        }
        assert(std::equal(counts.begin(),counts.end(),counts.rbegin()));
        const auto [lo,hi]=std::minmax_element(counts.begin(),counts.end());
        std::printf("root_frames=%d/13 range=%d..%d ",frames,*lo,*hi);
        return frames;
    }
};
constexpr Station Ford{{-6.14,-16.93,1.60},{-9.47,-16.40,1.60},{-15.80,-14.70,.30}};
constexpr Station Grove{{11.09,.57,1.67},{24.39,.57,1.67},{37.30,0.,1.80}};
constexpr Station Meadow{{44.34,.57,1.56},{56.34,.57,1.56},{62.14,1.77,.55}};


}
