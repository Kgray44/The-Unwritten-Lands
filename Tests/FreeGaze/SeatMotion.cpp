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
            auto Level=Ride.Tilt(1.,0.,1.);
            auto Still=Ride.Tilt(1.,0.,0.);
            assert(Level.Pitch==0. && Level.Roll==0. && Still.Pitch==0. && Still.Roll==0.);
        }
        assert(std::abs(Ride.Drop-56.*(1.-std::exp(-11.)))<1.e-8);
        assert(std::abs(Ride.Stroke-(1.-std::exp(-8.)))<1.e-8);
        double Previous=0.;
        for (int j=0;j<Rate;++j)
        {
            Ride.Advance(Hull,1./Rate,false,0.);
            const double Roll=Ride.Tilt(1.,0.,1.).Roll;
            assert(Roll<=Previous && Previous-Roll<=12./Rate+1.e-8);
            assert(Ride.Tilt(1.,0.,0.).Roll==0.);
            Previous=Roll;
        }
        auto T=Ride.Tilt(1.,0.,1.);
        auto Side=Ride.Tilt(0.,1.,1.);
        assert(std::abs(T.Pitch+1.8*(1.-std::exp(-8.)))<1.e-8 && T.Roll==-3.);
        assert(Side.Pitch==2. && Side.Roll<0.);
        FBlend Eye,Lens;
        Eye.Advance(true,0.,0.,true);
        double Yaw=82., Pitch=-8.;
        for(int j=0;j<Rate;++j)
        {
            AlignLook(Yaw,Pitch,Eye,1./Rate,.2,14.,false);
            const double Optical=AlignedOptics(Lens,Eye,true,1./Rate,.2,false,Eye.Weight(),Yaw,Pitch);
            if (Yaw!=0. || Pitch!=0.) assert(Optical==0.);
        }
        assert(Lens.Weight()==1. && Yaw==0. && Pitch==0.);
        assert(HeldPitch(74.,12.)==75. && HeldPitch(-80.,-10.)==-84.);
        assert(HeldPitch(-86.,-1.)==-86. && HeldPitch(85.,-2.)==83.);
        Lens={};
        Yaw=82.;
        for (int j=0;j<Rate;++j)
        {
            const double Old=Yaw;
            AlignLook(Yaw,Pitch,Eye,1./Rate,0.,14.,false);
            assert(Yaw>=0. && Yaw<=Old && Old-Yaw<=330./Rate+1.e-6);
            const double Optical=AlignedOptics(Lens,Eye,true,1./Rate,0.,false,Eye.Weight(),Yaw,Pitch);
            assert(Optical==(Yaw==0. ? 1. : 0.));
        }
        assert(Yaw==0.);
        Yaw=82.;
        AlignLook(Yaw,Pitch,Eye,1./Rate,0.,0.,false);
        assert(Yaw==0.);
        auto Forecast=Ride;
        Forecast.Advance({},.1,false);
        for(int i=0;i<Rate;i++)
        {
            Ride.Advance({},1./Rate,false);
            if ((i+1)*10==Rate) assert(std::abs(Forecast.Drop-Ride.Drop)<1.e-8);
        }
        assert(Ride.Drop==0. && Ride.Stroke==0. && Ride.Weight==0.);
        Ride.Advance(Hull,1.,true);
        assert(Ride.Weight==1. && Ride.Drop==56. && Ride.Stroke==0.);
        Ride.Advance({},0.,true);
        assert(Ride.Weight==0.);
    }
    std::puts("PASS measured support, tilt limits, level horizon, stroke, boarding and release at 24..165 Hz");
}
