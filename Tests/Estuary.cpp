#include "../Source/UnwrittenLands/CoastEstuary.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Coast;
    // Same phase and elevation on both sides of an excavated margin.
    // The exposed beach is dry while the wave in the channel is moving.
    const auto beach=ShorePoint(119.,-28.,.7,-.30,1.,.65,true,1.);
    const auto carved=ShorePoint(119.,-28.,.7,-.30,1.,.65,true,1.,.45);
    constexpr double e=1./64.;
    auto wave=[](double x,double y,double t){return Runup(x,y,t,-.30,1.);};
    assert(!beach.Wet && carved.Wet && beach.Height==carved.Height);
    assert(carved.VZ>.36 && carved.VZ<.38);
    assert(std::abs(carved.VZ-(wave(119.,-28.,.7+e)-wave(119.,-28.,.7-e))/(2.*e))<1.e-8);
    assert(std::abs(carved.SlopeX-(wave(119.+e,-28.,.7)-wave(119.-e,-28.,.7))/(2.*e))<1.e-8);
    assert(std::abs(carved.SlopeY-(wave(119.,-28.+e,.7)-wave(119.,-28.-e,.7))/(2.*e))<1.e-8);
    int n=0;
    for(double gain : {0.,.55,1.,2.})
    for(int sample=0;sample<720;++sample)
    {
        const double t=sample/30.;
        double last=-1.;
        for(int i=0;i<=100;++i)
        {
            const double d=-1.+.01*i;
            const double z=std::max(0.,-d-.29);
            const double tide=Runup(119.,-28.,t,d,gain);
            const double rise=.03;
            const double top=z+MouthShift(d,z,rise,tide);
            assert(std::isfinite(top));
            if(d<=-.69) assert(std::abs(top-z-rise)<1.e-6);
            if(d>=-.025) assert(std::abs(top-tide+.058)<1.e-6);
            if(i) assert(std::abs(top-last)<.055);
            last=top;
            ++n;
        }
    }
    std::printf("Estuary PASS %d tide samples\n",n);
}
