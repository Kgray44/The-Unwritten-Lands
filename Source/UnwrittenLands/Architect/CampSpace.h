#pragma once
#include "../Homestead/HomePhysics.h"

namespace Architect::Camp
{
constexpr double Magnitude(double X) {return X<0. ? -X : X;}
constexpr double Bay=360.,Half=Bay*.5,EdgeBand=32.;
constexpr double StepLimit=.5; // cm between independently grounded adjacent decks
constexpr double Approach=54.,Radius=42.,Height=196.;
constexpr int NoSide=-1;

// Aim in a strip along one edge. Leave corners ambiguous rather than
// moving the ghost by an entire bay after a small change in camera angle.
constexpr int Side(double X,double Y)
{
    const auto U=Magnitude(X),V=Magnitude(Y);
    if (U>=Half-EdgeBand && U<=Half+EdgeBand && V<Half-EdgeBand) return X>=0. ? 0 : 2;
    if (V>=Half-EdgeBand && V<=Half+EdgeBand && U<Half-EdgeBand) return Y>=0. ? 1 : 3;
    return NoSide;
}
constexpr double DX(int S) {return S==0 ? Bay : S==2 ? -Bay : 0.;}
constexpr double DY(int S) {return S==1 ? Bay : S==3 ? -Bay : 0.;}
constexpr bool Level(double A,double B) {return Magnitude(A-B)<=StepLimit;}

template<class Kind> constexpr bool Furniture(Kind K)
{
    return K==Kind::Table || K==Kind::Chair || K==Kind::Bed || K==Kind::Shelf ||
           K==Kind::Vase || K==Kind::Frame || K==Kind::Bench;
}

// Oriented rectangle separation in door coordinates. Reserve a standing
// capsule sweep on both faces of a closed or open sliding door. Objects
// wholly above it or entirely under the floor do not obstruct the walk.
constexpr bool Passage(double X,double Y,double Low,double High,double A,double B,double Cos,double Sin)
{
    if (Low>=Height || High<=0.) return true;
    const double U=Approach+Radius,V=Radius,C=Magnitude(Cos),S=Magnitude(Sin);
    return Magnitude(X)>=U+A*C+B*S || Magnitude(Y)>=V+A*S+B*C ||
        Magnitude(X*Cos+Y*Sin)>=A+U*C+V*S || Magnitude(Y*Cos-X*Sin)>=B+V*C+U*S;
}
}
