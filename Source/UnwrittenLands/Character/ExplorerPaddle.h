#pragma once

#include "ExplorerSeat.h"

namespace ExplorerPaddle
{
// Driftwood's open channel is signed. Port releases are negative.
inline double Signed(double Value)
{
    return std::isfinite(Value) ? std::clamp(Value,-1.,1.) : 0.;
}

struct Exchange
{
    double Lower,Slide,Relax;
    Exchange(bool Right,double Side,double Open,double Gap)
    {
        const double Sign=Right ? 1. : -1.;
        Lower=.5+.5*Sign*Signed(Side);
        const double Free=Sign*Signed(Open);
        const bool Support=Free<0. || (Free==0. && Lower<.5);
        Slide=Support ? ExplorerSeat::Ease(std::sqrt(2.*Lower)) : Lower;
        Relax=std::max(0.,Free);
        if (!Support && Lower>0. && Lower<1. && std::isfinite(Gap))
            Relax=std::max(Relax,ExplorerSeat::Ease((Gap-.2)/7.1));
    }
};

// Limit motion around the shoulder-wrist axis, never the hand's arrival.
// Project the last seated elbow onto the current two-link circle. Travel
// along the axis or a change in reach is unavoidable and is not clamped.
template<class Vector>
Vector Bend(const Vector& Pole,const Vector& Last,const Vector& Ray,
            double Upper,double Lower,double Dt,double HandSign)
{
    if (!(Dt>0. && Dt<=.10)) return Pole;
    ExplorerSeat::Reach Arc;
    const double Distance=Ray.Size();
    if (!Arc.Solve(Upper,Lower,Distance) || Arc.Height<1.) return Pole;
    const Vector Axis=Ray*(1./Distance);
    const Vector Rest=Last-Axis*(Last|Axis);
    if (Rest.Size()<.5) return Pole;
    const Vector From=Rest*(1./Rest.Size());
    const Vector Desired=Pole-Axis*(Pole|Axis);
    if (Desired.Size()<1.e-5) return From;
    const Vector To=Desired*(1./Desired.Size());
    const double Cos=std::clamp(double(From|To),-1.,1.);
    const double MaxArc=340.*Dt/Arc.Height;
    if (MaxArc>=3.141592653589793 || Cos>=std::cos(MaxArc)) return Pole;
    const Vector Along=To-From*Cos;
    const Vector Tangent=Along.Size()<1.e-5 ? (Axis^From)*HandSign : Along*(1./Along.Size());
    return From*std::cos(MaxArc)+Tangent*std::sin(MaxArc);
}
}
