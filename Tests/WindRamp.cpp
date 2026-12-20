#include "../Source/UnwrittenLands/WindRamp.h"
#include <cassert>
#include <cmath>
#include <cstdio>

static int CloudEdits()
{
    int cases=0;
    const double length=std::sqrt(2.);
    for (double clockStart : {.01,600.,86400.})
    for (double start : {6.,2.,-4.,0.})
    for (bool rising : {false,true})
    for (double first : {0.,1.,5.})
    {
        double time=clockStart;
        auto travel=[&](double t,double span,double gain){
            return t+.6*(gain-1.)*Coast::WindExposure(t,.35,rising,span);
        };
        double distance=travel(time,35.,2.1);
        const double old=start*(first*length*distance/(time*6.32455532));
        assert(Coast::CloudControl(start,first,distance,0.,length,time)==old);
        double offset=0., velocity=start, drift=first;
        auto edit=[&](double next,double scale,double moved){
            const double before=Coast::CloudControl(velocity,drift,distance,offset,length,time);
            offset+=Coast::CloudDistance(velocity,drift,distance)-Coast::CloudDistance(next,scale,moved);
            velocity=next;
            drift=scale;
            distance=moved;
            const double after=Coast::CloudControl(velocity,drift,distance,offset,length,time);
            assert(std::abs(before-after)<1.e-12);
            ++cases;
        };
        edit(-2.,first,distance);
        edit(-2.,1.1,travel(time,36.,2.2));
        edit(-2.,0.,distance);
        const double paused=Coast::CloudControl(velocity,drift,distance,offset,length,time)*time;
        time+=10.;
        distance=travel(time,36.,2.2);
        assert(std::abs(paused-Coast::CloudControl(velocity,drift,distance,offset,length,time)*time)<1.e-8);
        edit(start,first,travel(time,35.,2.1));
        const double future=Coast::CloudControl(velocity,drift,travel(time+3.,35.,2.1),offset,length,time+3.)*(time+3.);
        assert(std::abs(future-paused-start*first*(travel(time+3.,35.,2.1)-distance)*length/6.32455532)<1.e-8);
    }
    return cases;
}

int main()
{
    std::printf("Cloud edit continuity PASS %d cases\n",CloudEdits());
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
