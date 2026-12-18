#include "../../Source/UnwrittenLands/Camera/GazeMotion.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace FreeGaze;

int main()
{
    // A waymark can be at the water's edge. No prior dry touchdown
    // is available if the first supported step lands in the creek.
    FWadingSupport Bank;
    FWaterPlant Empty;
    Empty.Ready=true;
    Bank.Advance(Empty,1./60.,0.,true);
    Bank.Advance({1.,21.,true},1./60.,1.,true);
    assert(Bank.Shift<0.);
    // Re-enabling sway or losing the gear sample cannot replay a plant.
    Bank.Advance(Empty,1./60.,0.,false);
    Bank.Advance({1.,21.,true},1./60.,1.,true);
    assert(Bank.Shift==0.);
    Bank={};
    Bank.Advance(Empty,1./60.,0.,true);
    Bank.Advance({},1./60.,1.,true);
    Bank.Advance({2.,21.,false},1./60.,1.,true);
    assert(Bank.Shift==0.);
    // A malformed new depth releases the prior load immediately.
    Bank.Advance({3.,21.,false},1./60.,1.,true);
    const double Held=Bank.Shift;
    Bank.Advance({4.,std::numeric_limits<double>::quiet_NaN(),false},1./60.,1.,true);
    assert(Bank.Load==0. && Bank.Shift>0. && Bank.Shift<Held);
    for (int Rate : {24,30,60,90,120,165})
    {
        const double Dt=1./Rate;
        double Top=0.,Peak=0.;
        for (int Sign : {-1,1})
        {
            FStepContext Step;
            Step.InWater=true;
            Step.Foot={7.,32.,Sign<0};
            FEyeMotion With,Without;
            auto sample=[&](double Delta,bool Ground=true)
            {
                const double Value=With.Sample(Delta,430.,0.,Ground,!Ground,1.,1.,1.,{},430.,0.,0.,Step);
                auto Baseline=Step;
                Baseline.Foot={};
                assert(Value==Without.Sample(Delta,430.,0.,Ground,!Ground,1.,1.,1.,{},430.,0.,0.,Baseline));
                assert(With.Nod(With.DriftX)==Without.Nod(Without.DriftX));
                assert(With.Sway(0.)==0.);
                return Sign*(With.Sway(1.)-Without.Sway(1.));
            };
            // Entering the camera with an old footfall must stay quiet.
            assert(sample(Dt)==0.);
            Step.Foot.Stamp+=1.;
            for (int I=1;I<=2*Rate;++I)
            {
                const double Shift=sample(Dt);
                const double T=Dt*I;
                const double Exact=2.25*1.6*(std::exp(-6.*T)-std::exp(-16.*T));
                assert(std::abs(Shift-Exact)<.00023 && Shift>=0.);
                if (Shift>Top) { Top=Shift; Peak=T; }
            }
            assert(Top>1.21 && Top<1.26 && Peak>.07 && Peak<.13);
            assert(sample(Dt)==0.);
            Step.Foot.Stamp=1.;
            assert(sample(Dt)==0.);
            Step.Foot.Stamp=9.;
            assert(sample(Dt,false)==0. && sample(Dt)==0.);
            for (double Depth : {0.,-1.,1.,std::numeric_limits<double>::quiet_NaN()})
            {
                Step.Foot.Stamp+=1.;
                Step.Foot.Depth=Depth;
                assert(sample(Dt)==0.);
            }
            Step.Foot={15.,10.5,Sign<0};
            const double Half=sample(.1);
            assert(Half>.61 && Half<.63);
            Step.Sway=0.;
            assert(sample(Dt)==0.);
            Step.Sway=1.;
            assert(sample(Dt)==0.);
            Step.Foot.Stamp=16.;
            assert(sample(.6)==0. && sample(Dt)==0.);
            Step.Foot={21.,26.,Sign<0};
            const double First=sample(Dt);
            assert(First>0.);
            const double InAir=sample(Dt,false);
            assert(InAir<First && InAir>0.);
            Step.Foot.Stamp=20.;
            const double OutOfOrder=sample(Dt);
            Step.Foot.Stamp=21.;
            assert(OutOfOrder<InAir && sample(Dt)<OutOfOrder);
            Step.Foot.Stamp=-1.;
            sample(Dt);
            Step.Foot.Stamp=22.;
            assert(sample(Dt)>First*.99);
            for (int K=0;K<Rate*2;++K)
            {
                Step.Foot.Stamp+=Dt;
                With.Sample(Dt,430.,0.,true,false,1.,1.,1.,
                            {90.,Sign*12.,-Sign*12.},430.,0.,0.,Step);
                assert(std::abs(With.Sway(1.))<=2.972501);
            }
        }
        std::printf("%d Hz support %.4f cm peak at %.4f s\n",Rate,Top,Peak);
    }
    // Replay depth and side from Embodiment's recorded creek crossing.
    // Relative plant times are rounded to 60 Hz. This is an offline load
    // check with a normal walking speed, not a new rendered water trial.
    struct Contact { int Tick; double Depth; bool Left; };
    constexpr Contact Creek[]={{34,0.,true},{58,6.440,false},{79,21.565,true},{92,.866,false},
                               {116,0.,true},{146,0.,false},{150,0.,true}};
    FWadingSupport Water;
    FWaterPlant Foot;
    double Lo=0.,Hi=0.;
    for (int I=0;I<205;++I)
    {
        for (const auto& Step:Creek)
            if (I==Step.Tick) Foot={I/60.,Step.Depth,Step.Left};
        Water.Advance(Foot,1./60.,I<146 ? 1. : 0.,true);
        Lo=std::min(Lo,Water.Shift*2.25);
        Hi=std::max(Hi,Water.Shift*2.25);
        if (I<58) assert(Water.Shift==0.);
        if (I==64) assert(Water.Shift>0.);
        if (I==85) assert(Water.Shift<0.);
    }
    std::printf("Creek left %.4f cm right %.4f cm final %.6f cm\n",Lo,Hi,Water.Shift*2.25);
    assert(Lo< -1. && Lo> -1.26 && Hi>.1 && Hi<.3 && Water.Shift==0.);
    FWadingSupport Steps;
    FWaterPlant Next{1.,30.,true};
    Steps.Advance(Next,.01,1.,true);
    for (int I=0;I<300;++I)
    {
        if (I%10==0) { Next.Stamp+=.16; Next.Left=!Next.Left; }
        const double Before=Steps.Shift;
        Steps.Advance(Next,I%2 ? .013 : .019,1.,true);
        assert(std::abs(Steps.Shift)<.7 && std::abs(Steps.Shift-Before)<.42);
    }
    Steps.Advance(Next,.22,0.,true);
    Steps.Advance(Next,.22,0.,false);
    assert(Steps.Load==0. && Steps.Shift==0.);
}
