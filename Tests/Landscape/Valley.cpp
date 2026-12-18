#include "../../Source/UnwrittenLands/Landscape/Valley.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Mosaic;
    assert(Shelter(8.,-100.,19.,1.)==0.);
    const auto banks=Shelter(8.,11.,12.,.7);
    assert(banks==Shelter(8.,12.,11.,.7) && banks>.9);
    assert(Shelter(8.,8.,12.,.7)<banks);
    const auto dawn=Valley(banks,6.5,5.8,.0192,1.,.12,0.,0.);
    const auto day=Valley(banks,9.,8.,.009,6.,.5,0.,0.);
    const auto rain=Valley(banks,17.,4.5,.021,10.,.6,.58,.5);
    const auto storm=Valley(banks,20.,3.2,.044,17.,.9,.9,.85);
    const auto night=Valley(banks,-8.,0.,.014,2.5,.14,0.,0.);
    assert(dawn.Height>day.Height && night.Height>day.Height && storm.Radial>rain.Radial);
    assert(dawn.Height>Valley(0.,6.5,5.8,.0192,1.,.12,0.,0.).Height);
    assert(Valley(1.,22.,8.,.01,13.,.9,0.,0.).Height==0.);
    assert(Valley(NAN,22.,8.,.01,13.,.9,0.,0.).Height==0.);
    for (double cm:{1100.,1500.,2000.})
    for (double cover:{0.,.5,1.})
    {
        const double h=cm/Falloff(cm,cover);
        assert(h>=1.64 && h<=2.51);
        for (int i=0;i<=360;++i)
        {
            double t=i/360.;
            const auto f=Valley(cover,6.+t*14.,5.-2.*t,.018+.025*t,1.+16.*t,t,t,t);
            assert(f.Height>=0. && f.Radial>=0. && f.Height<=1.01 && f.Radial<=.123);
        }
    }
    std::printf("illustrative height response %.3f %.3f %.3f %.3f %.3f\n",
        dawn.Height,day.Height,rain.Height,storm.Height,night.Height);
}
