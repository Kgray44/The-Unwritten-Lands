#pragma once
#include "../Homestead/HomeSpan.h"
#include <array>

// Inset the probes by one millimetre to avoid tracing the shared boundary.
// A shifted or partial fit is sampled on the actual intersection rectangle.
namespace Architect::Mill
{
constexpr double ClearanceCm=.02;
struct Footprint
{
    double X0=0,X1=0,Y0=0,Y1=0;
    constexpr bool Valid() const {return X1>X0 && Y1>Y0;}
};

constexpr Footprint PatchOnSeat(const HomeSpan::Seat& Seat,const HomeSpan::Pose& Pose,int Sign)
{
    if ((Sign!=1 && Sign!=-1) || Pose.Turn || Pose.Y || Pose.Size.Width<=0 || Pose.Size.Length<=0)
        return {};
    const double Half=Pose.Size.Width*.5,Pad=Seat.Width*.5;
    const double Low=Pose.X-Half>Seat.CentreX-Pad ? Pose.X-Half : Seat.CentreX-Pad;
    const double High=Pose.X+Half<Seat.CentreX+Pad ? Pose.X+Half : Seat.CentreX+Pad;
    const double End=Pose.Size.Length*.5<Seat.Outer ? Pose.Size.Length*.5 : Seat.Outer;
    return {Low+1.,High-1.,Sign>0 ? Seat.Inner+1. : 1.-End,Sign>0 ? End-1. : -1.-Seat.Inner};
}
}
