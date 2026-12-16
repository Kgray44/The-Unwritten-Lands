#include "../Source/UnwrittenLands/WindRamp.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    int count=0;
    for(double span : {3.,7.,35.,120.})
    for(bool rising : {false,true})
    for(int k=0;k<=10;++k)
    {
        double start=k*.1;
        auto exposure=[=](double t){return Coast::WindExposure(t,start,rising,span);};
        assert(exposure(-1.)==0.);
        for(int step=1;step<=200;++step)
        {
            double t=span*step/100.;
            double p=std::clamp(start+(rising?t:-t)/span,0.,1.);
            double speed=p*p*(3.-2.*p);
            constexpr double h=.0001;
            assert(std::abs((exposure(t+h)-exposure(t-h))/(2*h)-speed)<1.e-6);
            assert(exposure(t)>=0. && exposure(t)<=t+1.e-8);
            double extra=Coast::WindExposure(0.,p,!rising,span);
            assert(extra==0.);
            ++count;
        }
    }
    std::printf("Wind phase PASS %d cases\n",count);
}
