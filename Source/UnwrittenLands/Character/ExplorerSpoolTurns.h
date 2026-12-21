#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

// Centreline geometry in cm. Starting at the hub, traverse the barrel and
// round the end of each layer over half a revolution. All positions and
// rotations are functions of remaining length, never of time or camera yaw.
namespace ExplorerSpool
{
struct FWinding
{
    static constexpr double Tau=2.*std::numbers::pi;
    static constexpr int Samples=32, Half=Samples/2, MaxLayers=12;
    struct FPoint { double X,R,Turns; };
    struct FLayer
    {
        double Start=0.,Straight=0.;
        std::array<double,Half+1> Arc{};
        double End() const {return Start+Straight+Arc[Half];}
    };
    std::array<FLayer,MaxLayers> Layers{};
    int Count=0,Passes=0;
    double Radius=0.,Pitch=0.,Core=0.,Stock=0.,HalfWidth=0.,Rim=0.;

    // Match the axial derivative of the two helices at the crossover.
    static double Bend(double T) {return Tau*T-(.5-1./Tau)*std::sin(2.*Tau*T);}
    double Centre(int I) const {return Core+Radius+I*Pitch;}
    double Speed(int I,double T) const
    {
        const double R=Centre(I)+.5*Pitch*(1.-std::cos(Bend(T)));
        const double Slope=Tau-(Tau-2.)*std::cos(2.*Tau*T);
        return std::hypot(R*Tau,.5*Pitch*Slope);
    }
    bool Build(double R,double Length)
    {
        Count=0;
        if (!(R>=.25 && R<=1.75 && Length>0. && Length<=2400.)) return false;
        Radius=R; Stock=Length;
        Pitch=2.14*R;
        Core=std::max(4.,4.8*R);
        Passes=std::clamp(int((9.+8.4*R)/Pitch),4,18);
        HalfWidth=.5*(Passes+1)*Pitch+R+.55;
        for (int I=0;I<MaxLayers;++I)
        {
            auto& L=Layers[I];
            L.Start=I ? Layers[I-1].End() : 0.;
            L.Straight=Passes*std::hypot(Tau*Centre(I),Pitch);
            for (int J=0;J<Half;++J)
            {
                const double T=double(J)/Samples,H=1./Samples;
                L.Arc[J+1]=L.Arc[J]+(H/6.)*(Speed(I,T)+4.*Speed(I,T+.5*H)+Speed(I,T+H));
            }
            if (Length<=L.End())
            {
                Count=I+1;
                Rim=At(I,Stop(I,Length)).R+R+1.1;
                return true;
            }
        }
        return false;
    }
    // Layer-local turns. A stopped roll returns identical bits. Take-up
    // traverses the identical table backwards, including partial layers.
    double Stop(int I,double Left) const
    {
        const auto& L=Layers[I];
        if (Left<=L.Start) return 0.;
        if (Left>=L.End()) return Passes+.5;
        const double S=Left-L.Start;
        if (S<=L.Straight) return Passes*(S/L.Straight);
        const double D=S-L.Straight;
        int J=0;
        while (J+1<Half && L.Arc[J+1]<D) ++J;
        const double U=std::clamp((D-L.Arc[J])/(L.Arc[J+1]-L.Arc[J]),0.,1.);
        return Passes+(J+U)/Samples;
    }
    FPoint At(int I,double T) const
    {
        const double Sign=(I&1) ? -1. : 1.;
        const double Angle=Bend(std::max(0.,T-Passes));
        const double X=std::min(T,double(Passes))-.5*Passes+.5*std::sin(Angle);
        return {Sign*Pitch*X,Centre(I)+.5*Pitch*(1.-std::cos(Angle)),I*(Passes+.5)+T};
    }
    FPoint Tip(double Left) const
    {
        int I=0;
        while (I+1<Count && Left>Layers[I].End()) ++I;
        return At(I,Stop(I,Left));
    }
};
}
