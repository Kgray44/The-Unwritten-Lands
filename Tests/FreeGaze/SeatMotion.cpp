#include "../../Source/UnwrittenLands/Camera/GazeSeat.h"
#include <cassert>
#include <limits>
#include <cstdio>
using namespace FreeGaze;
int main()
{
    const FSeatSample Hull{.3,-.4,std::sqrt(.75),1.,56.,1.};
    assert(Hull.Valid());
    for (int i=0;i<7;i++)
    {
        auto Bad=Hull;
        if (i==0) Bad.Pull=std::numeric_limits<double>::quiet_NaN();
        if (i==1) Bad.Z=-1.;
        if (i==2) Bad.X=0.;
        if (i==3) Bad.Weight=1.1;
        if (i==4) Bad.Drop=77.;
        if (i==5) Bad.Pull=-1.1;
        if (i==6) Bad.Weight=-.01;
        assert(!Bad.Valid());
    }
    for (int Rate : {24,30,60,90,120,165})
    {
        FSeatMotion Ride;
        double Last=0.;
        for(int i=0;i<Rate;i++)
        {
            Ride.Advance(Hull,1./Rate,false);
            assert(Ride.Drop>Last && Ride.Drop<=56.);
            Last=Ride.Drop;
            auto Level=Ride.Tilt(1.,0.,1.,1.);
            auto Still=Ride.Tilt(1.,0.,0.,0.);
            assert(Level.Pitch==0. && Level.Roll==0. && Still.Pitch==0. && Still.Roll==0.);
        }
        assert(std::abs(Ride.Drop-56.*(1.-std::exp(-11.)))<1.e-8);
        assert(std::abs(Ride.Stroke-(1.-std::exp(-8.)))<1.e-8);
        auto T=Ride.Tilt(1.,0.,0.,1.);
        auto Side=Ride.Tilt(0.,1.,0.,1.);
        assert(std::abs(T.Pitch+1.8*(1.-std::exp(-4.)))<1.e-8 && T.Roll==-3.);
        assert(Side.Pitch==2. && Side.Roll<0.);
        for(int i=0;i<Rate;i++) Ride.Advance({},1./Rate,false);
        assert(Ride.Drop==0. && Ride.Stroke==0. && Ride.Weight==0.);
        Ride.Advance(Hull,1.,true);
        assert(Ride.Weight==1. && Ride.Drop==56. && Ride.Stroke==0.);
        Ride.Advance({},0.,true);
        assert(Ride.Weight==0.);
    }
    std::puts("PASS measured support, tilt limits, level horizon, stroke, boarding and release at 24..165 Hz");
}
