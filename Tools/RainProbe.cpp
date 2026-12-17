// Portable C++17. Check the delayed front and local precipitation field.
#include "../Source/UnwrittenLands/CoastRain.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Coast;
    assert(RainRamp(0.f,1.f,.26f)==0.f);
    assert(RainRamp(1.f,0.f,.64f)==0.f);
    assert(SurfaceWater(0.,0.f,1.f,2.,10.)==0.);
    const double wet=SurfaceWater(0.,0.f,1.f,20.,10.);
    assert(wet>.8 && wet<.9);
    const double cleared=SurfaceWater(wet,1.f,0.f,10.,10.);
    assert(cleared>.65 && cleared<wet);
    assert(SurfaceWater(cleared,0.f,1.f,0.,10.)==cleared);
    assert(std::abs(SurfaceWater(wet,1.f,0.f,55.,10.)-cleared/std::exp(1.))<1.e-9);
    assert(SurfaceWater(wet,1.f,0.f,600.,10.)<.00001);
    std::printf("Wet after 20 s %.3f, 10 s into clearing %.3f\n",wet,cleared);
    for (int i=0;i<=100;++i)
    {
        const float age=i*.01f;
        const float snapshot=RainRamp(0.f,.58f,age);
        assert(RainRamp(snapshot,1.f,0.f)==snapshot);
        assert(RainRamp(snapshot,0.f,0.f)==snapshot);
        assert(RainRamp(snapshot,1.f,1.f)==1.f);
        assert(RainRamp(snapshot,0.f,1.f)==0.f);
    }
    float low=1.f, high=0.f;
    for (int i=-3000;i<=3000;++i)
    {
        const float x=i*.25f;
        const float rain=Shower(x,-17.f,0.f);
        low=std::min(low,rain);
        high=std::max(high,rain);
        assert(std::abs(Shower(x+71.f,-17.f,100.f)-rain)<.0001f);
        assert(std::abs(Shower(x+.01f,-17.f,0.f)-rain)<.001f);
        const double p=NearEye(x,123.,15.);
        assert(p>=108. && p<138.);
        assert(NearEye(p,123.,15.)==p);
        if (p>109. && p<137.) assert(NearEye(x,123.5,15.)==p);
    }
    assert(low>.21f && low<.3f && high>.95f && high<=1.f);
    std::printf("Rain probe passed, spatial multiplier %.3f to %.3f\n",low,high);
}
