#pragma once

#include "Fittings.h"
#include <cmath>

namespace Ingenuity::Fittings
{
// Command and actual opening in quarter settings. The plate owns this
// motion. Both the hydraulic integral and wheel sample the same response.
struct GateMotion
{
    double Position=0.,Velocity=0.;
    bool Moving(int Opening) const {return Position!=Opening || Velocity!=0.;}
    double At(double Seconds,int Opening) const
    {
        auto State=*this;
        State.Advance(Seconds,Opening);
        return State.Position;
    }
    bool Advance(double Seconds,int Opening)
    {
        if (Seconds<=0. || !FitDetail::Finite(Seconds) || Opening<0 || Opening>4 ||
            !Moving(Opening)) return false;
        constexpr double Rate=22.;
        const double Old=Position;
        // Closed-form critically damped response. On reversal the operator
        // arrests the old turn rather than winding farther into a stop.
        if ((Opening-Position)*Velocity<=0.) Velocity=0.;
        const double Elapsed=std::min(1.,Seconds);
        const double Decay=std::exp(-Rate*Elapsed);
        const double Error=Position-Opening;
        const double Slope=Velocity+Rate*Error;
        Position=std::clamp(Opening+(Error+Elapsed*Slope)*Decay,0.,4.);
        Velocity=(Velocity-Elapsed*Rate*Slope)*Decay;
        if (std::abs(Position-Opening)<.0005 || (Old-Opening)*(Position-Opening)<=0.)
        {
            Position=Opening;
            Velocity=0.;
        }
        return Position!=Old;
    }
};

// A primed line has no independent inventory. A's actual volume determines
// marker phase in both directions. Interpolate the last accepted displacement
// only, without predicting the next transfer or carrying flow across a cut.
class FlowMotion
{
    double From=0.,Accepted=0.,Age=0.,Duration=0.;
    int Direction=0;
public:
    double Distance=0.;
    bool Visible() const {return Direction!=0;}
    void Advance(double Seconds,std::int64_t VolumeA,std::int64_t SignedUL,double RateM3s,double AreaM2)
    {
        if (!SignedUL || !FitDetail::Finite(Seconds) || Seconds<0. ||
            !FitDetail::Finite(RateM3s) || !(RateM3s*double(SignedUL)>0.) ||
            !FitDetail::Finite(AreaM2) || AreaM2<=0.)
        {
            Direction=0;
            return;
        }
        const int Sign=SignedUL>0 ? 1 : -1;
        const double CmPerUL=1.e-7/AreaM2;
        const double Target=-double(VolumeA)*CmPerUL;
        if (Direction!=Sign || Target!=Accepted)
        {
            const double Start=Target-double(SignedUL)*CmPerUL;
            From=Direction==Sign && Sign*(Target-Distance)>0. ? Distance : Start;
            Accepted=Target;
            Age=0.;
            Duration=double(SignedUL)*1.e-9/RateM3s;
            Direction=Sign;
        }
        Age=std::min(Duration,Age+Seconds);
        Distance=Age>=Duration ? Accepted : From+(Accepted-From)*(Age/Duration);
    }
};

// Physical centreline in the rig's YZ plane. Reversing a fitting changes
// its entry port. A mitred elbow has two distinct 20 cm legs.
inline Point FlowPoint(const Piece& P,int Entry,double Fraction)
{
    const double T=std::clamp(Fraction,0.,1.);
    const double F=Entry==1 ? 1.-T : T;
    auto Between=[](Point A,Point B,double U) -> Point
    {
        return {A.Y+(B.Y-A.Y)*U,A.Z+(B.Z-A.Z)*U};
    };
    const Point A=P.Port(0);
    if (P.Type==Kind::TankA || P.Type==Kind::TankB) return Between(A,P.Pos,F);
    const Point B=P.Port(1);
    if (P.Type!=Kind::Elbow) return Between(A,B,F);
    return F<=.5 ? Between(A,P.Pos,F*2.) : Between(P.Pos,B,F*2.-1.);
}
}
