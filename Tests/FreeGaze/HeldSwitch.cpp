#include "../../Source/UnwrittenLands/Camera/GazeMotion.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace FreeGaze;

int main()
{
    // Replay a held side look while the eye comes in, then reverse V
    // before it arrives. Compare the old view basis with the walking
    // basis. The actual Unreal probe reads the latter after each edge.
    for (int Hz : {24,30,60,90,120,165})
    for (double Speed : {430.,760.})
    for (double Sign : {-1.,1.})
    {
        FEyeMotion Old, Forward, Sidestep;
        FBlend Blend;
        const double Dt=1./Hz;
        const double Across=Sign*std::sin(82.*3.141592653589793/180.);
        double Peak=0.;
        for (int I=0;I<2*Hz;++I)
        {
            const bool In=I>=Hz && I<Hz+Hz/4;
            const double Weight=Blend.Advance(In,Dt,.4,false);
            auto Step=[&](FEyeMotion& Motion,double Lateral)
            {
                FStepContext Sample;
                Sample.Strafe=Lateral;
                Sample.Advancing=true;
                Motion.Sample(Dt,Speed,0.,true,false,1.,0.,0.,{90.,12.,8.},
                    Speed*std::sqrt(1.-Lateral*Lateral),Speed*Lateral,0.,Sample);
            };
            Step(Old,In ? 0. : -Across);
            Step(Forward,0.);
            Step(Sidestep,Sign);
            assert(Forward.Balance==0.);
            Peak=std::max(Peak,std::abs(Weight*Old.Balance));
        }
        assert(Peak>.1 && Sign*Sidestep.Balance>1.44);
        if (Hz==60 && Sign>0.)
            std::printf("Forward at %.0f cm/s: old %.4f cm false lean, corrected %.4f, real strafe %.4f\n",
                Speed,Peak,Forward.Balance,Sidestep.Balance);
    }
    int Cases=0;
    assert(HeldEntryYaw(170.,std::numeric_limits<double>::quiet_NaN())==0.);
    for (const int Rate : {24,30,60,90,120,165,0})
    for (const double Duration : {0.,.12,.35,.6})
    for (const double Gain : {0.,6.,14.,24.})
    for (const double Start : {-179.,-83.,-82.,-22.,0.,25.,82.,98.,175.})
    for (const bool Reverse : {false,true})
    {
        FBlend Eye;
        double Yaw=Start, Age=0.;
        const double Sign=Start>=0. ? 1. : -1.;
        const double Limit=GlanceYaw(Start,0.);
        for (int i=0;i<360 && Eye.Weight()!=1.;++i)
        {
            const double Dt=Rate>0 ? 1./Rate : (i==2 ? .113 : (i%2 ? .008 : .023));
            if (Reverse && i>=2 && i<=3)
            {
                Eye.Advance(false,Dt,Duration,false);
                continue;
            }
            const double Before=Yaw;
            if (std::abs(Yaw)>=82.)
            {
                assert(HeldEntryYaw(Yaw,Sign*20.)==Yaw);
                assert(HeldEntryYaw(Yaw,-Sign*.5)==Yaw-Sign*.5);
            }
            const double Step=HeldEntry(Yaw,Eye,Dt,Duration,Gain,false);
            assert(Step>=0. && Step<=Dt);
            if (Duration>0.) assert(std::abs(Yaw-Before)<=330.*Dt+1.e-7);
            assert(std::abs(Yaw-Limit)<=std::abs(Before-Limit)+1.e-8);
            if (std::abs(Start)<=82.) assert(Yaw==Start);
            Eye.Advance(true,Step,Duration,false);
            Age+=Dt;
        }
        assert(Eye.Weight()==1. && std::abs(Yaw-Limit)<1.e-6 && Age<1.5);
        assert(HeldEntryYaw(Yaw,Sign*-1.)==Yaw-Sign);
        double Pitch=-41.;
        for (int i=0;i<240 && (Yaw!=0. || Pitch!=0.);++i)
            AlignToEye(Yaw,Pitch,Eye,1./120.,1.,Gain,false);
        assert(Pitch==0. && Yaw==0.);
        ++Cases;
    }
    // Release on either side of a reversal. Compare a 100 ms preview
    // with six actual 60 Hz updates. Keep angular and path checks
    // independent as a released look never throttles outward travel.
    for (int Begin=1;Begin<=23;++Begin)
    for (const double Sign : {-1.,1.})
    for (const double Amount : {10.,68.,160.})
    {
        FBlend Eye;
        double Yaw=Amount*Sign;
        for (int i=0;i<Begin;++i)
            Eye.Advance(true,HeldEntry(Yaw,Eye,1./60.,.4,14.,false),.4,false);
        const auto Partial=Eye;
        const double Start=Yaw;
        for (bool In : {false,true})
        {
            Eye=Partial;
            Yaw=Start;
            auto Preview=Eye;
            double Next=Yaw;
            auto Update=[&](FBlend& Body,double& Angle,double Dt)
            {
                double Pitch=0., Step=Dt;
                if (In) Step=AlignToEye(Angle,Pitch,Body,Dt,.4,14.,false);
                else Angle=ReturnAngle(Angle,Dt,14.);
                Body.Advance(In,Step,.4,false);
            };
            Update(Preview,Next,.1);
            for (int i=0;i<6;++i) Update(Eye,Yaw,1./60.);
            assert(std::abs(Yaw-Next)<1.e-7 && Yaw*Sign>=0.);
            assert(std::abs(Eye.Weight()-Preview.Weight())<1.e-6);
            ++Cases;
        }
    }
    std::printf("Held entry %d cases\n",Cases);
}
