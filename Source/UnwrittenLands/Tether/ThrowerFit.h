#pragma once
#include "../Engineering/Strand.h"

namespace Tether::ThrowerFit
{
using Ingenuity::Flex::Point;

// Centimetres in the thrower and shoulder frames respectively.
inline constexpr Point RightGrip{-23.,0.,-8.},Palm{26.,18.,0.};
inline constexpr double ChestDrop=20.,RaiseRate=7.5,LowerPitch=-23.,LowerRoll=-9.;
inline constexpr double StartZ=.27,FullZ=.53;
constexpr double Ease(double T) {return T*T*(3.-2.*T);}

// Let the wrist lower on aim release but keep the upper arm raised
// through flight. The eye blend removes this offset in first person.
inline Point Brace(Point Forward,Point Ahead,double EyeWeight,double Low,bool Flying)
{
    const double Raised=Flying ? 1. : 1.-Low;
    const double T=std::clamp((Forward.Z-StartZ)/(FullZ-StartZ),0.,1.);
    const double Weight=Raised*(1.-EyeWeight)*Ease(T);
    return (Ahead*12.+Point{0.,0.,41.}-Forward*Palm.X)*Weight;
}
}
