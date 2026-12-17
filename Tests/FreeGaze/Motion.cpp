#include "../../Source/UnwrittenLands/Camera/GazeMotion.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace FreeGaze;

int main()
{
    for (const double Length : {150.,325.,600.})
        for (const double Room : {25., 76., 86., 110.})
        {
            double Previous=0.;
            for (int I=0; I<=900; ++I)
            {
                const double Degrees=I*.1;
                const double Pitch=ArmPitch(Degrees,Room,Length);
                assert(Pitch>=Previous && Pitch<=Degrees+1.e-8);
                assert(Pitch-Previous<=.100001);
                assert(Length*std::sin(Pitch/57.29577951308232)<=Room+1.e-6);
                assert(ArmPitch(-Degrees,Room,Length)==-Degrees);
                Previous=Pitch;
            }
        }
    for (const int Hz : {30,60,90,120,165,0})
    {
        const double Variable[] = {.003,.012,.027,.085,.008,.006,.024,.009,.014};
        int N=0;
        auto Step = [&]() { return Hz ? 1./Hz : Variable[N++%9]; };
        double X=0., Z=0., T=0.;
        while (T<2.)
        {
            const double Dt=std::min(Step(),2.-T);
            X=Lag(X,760.*Dt,22.,Dt,38.);
            Z=Lag(Z,180.*Dt,14.,Dt,16.);
            assert(X<=0. && X>=-38. && Z<=0. && Z>=-16.);
            T+=Dt;
        }
        assert(std::abs(X+760./22.)<1e-6 && std::abs(Z+180./14.)<1e-6);
        const double Peak=X;
        double Rest=0.;
        while (X<-.5)
        {
            const double Dt=Step(), Prev=X;
            X=Lag(X,0.,22.,Dt,38.);
            assert(Prev<=X && X<=0.);
            Rest+=Dt;
            assert(Rest<.3);
        }
        X=Lag(Peak,-760.*.12,22.,.12,38.);
        assert(X>0. && X<38.);
        FBlend View;
        T=0.;
        double PrevBlend=0.;
        while (T<.4)
        {
            double Dt=std::min(Step(),.4-T);
            T+=Dt;
            double AlphaNow=View.Advance(true,Dt,.4,false);
            assert(AlphaNow>=PrevBlend && AlphaNow<=1.);
            PrevBlend=AlphaNow;
        }
        assert(PrevBlend==1.);
        for (int I=0; I<100; ++I)
        {
            double Up=View.Advance(false,.12,.4,false);
            assert(Up>0. && Up<1. && View.Advance(true,0.,.4,false)==Up);
            assert(View.Advance(true,.12,.4,false)==1.);
        }
        assert(View.Advance(false,.01,0.,false)==0.);
        assert(View.Advance(true,.01,.5,true)==1.);
        assert(View.Advance(false,1.,.5,false)==0.);
        FClearance Arm;
        assert(Arm.Solve(325.,325.,.01,12.,true)==325.);
        assert(Arm.Solve(325.,125.,.01,12.,false)==125.);
        for (int I=0; I<15; ++I)
        {
            assert(Arm.Solve(325.,325.,.02,12.,false)<=125.);
            assert(Arm.Solve(325.,124.-I,.01,12.,false)==124.-I);
        }
        T=0.;
        while (Arm.Limited)
        {
            const double Dt=Step(), Prev=Arm.Length;
            Arm.Solve(325.,325.,Dt,12.,false);
            assert(Arm.Length>=Prev && Arm.Length<=325.);
            T+=Dt;
            assert(T<.8);
        }
        std::printf("%d Hz sprint %.3f cm slope %.3f cm stop<0.5 %.4fs clear<0.1 %.4fs\n",Hz,Peak,Z,Rest,T);
    }
    assert(Lag(3.,1.,0.,.03,38.)==0.);
    assert(Lag(3.,1.,22.,0.,38.)==0.);
    assert(Lag(3.,1.,22.,2.,38.)==0.);
    assert(Lag(3.,1.,22.,std::numeric_limits<double>::quiet_NaN(),38.)==0.);
    assert(Lag(3.,2000.,22.,.02,38.)==-38.);
    std::puts("GAZE_MOTION PASS");
}
