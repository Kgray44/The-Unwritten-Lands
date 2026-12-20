#pragma once

#include "../Engineering/Strand.h"
#include <cmath>
#include <numbers>

namespace Tether::HeadGeometry
{
using Ingenuity::Flex::Point;

// The same centimetre datums drive the three visible terminal rails and
// their contact samples. The nose is the origin, +X into the support.
inline constexpr int Count=3;
inline constexpr Point Hinge{-1.4,0.,1.1}, Elbow{-4.6,0.,2.36}, Toe{-6.3,0.,.92};
inline constexpr double Width=.6, Depth=.55, Folded=8., Sweep=40.;

inline double Ring(int Index) { return Index*2.*std::numbers::pi/Count; }
inline double Pitch(double Open) { return Folded-Sweep*Open; }

// Mirrors Ring * FRotator(Pitch,0,0) on the terminal rail in FieldThrower.
// Only fully opened hooks can present a bearing face.
inline Point Deployed(Point P,int Index)
{
    const double A=Pitch(1.)*std::numbers::pi/180.;
    const double X=Hinge.X+P.X*std::cos(A)-P.Z*std::sin(A);
    const double R=Hinge.Z+P.X*std::sin(A)+P.Z*std::cos(A);
    return {X,-R*std::sin(Ring(Index)),R*std::cos(Ring(Index))};
}
}
