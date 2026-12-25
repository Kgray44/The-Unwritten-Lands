#pragma once
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::HanamiMeadowIrregular
{
// Separate research geometry: doubled bounded proposal budget, same final
// root/patch budgets. Cranley-Patterson shifted low-discrepancy candidate
// sequence plus deterministic point jitter, then physically spaced acceptance.
// No axis-aligned lattice or measured alpha/visual cover assumption.
inline constexpr unsigned CandidateCap=162;
inline constexpr double MinCenterM=.18,MarginM=.10,SpanM=1.80;
struct Point{double X,Y;};
inline double Fraction(double X){return X-std::floor(X);}
inline Point Candidate(unsigned N,double ShiftX,double ShiftY,double JitterX,double JitterY){
    constexpr double A=.7548776662466927,B=.5698402909980532;
    return {MarginM+SpanM*Fraction(ShiftX+(double(N)+.5)*A+.065*(JitterX-.5)),
            MarginM+SpanM*Fraction(ShiftY+(double(N)+.5)*B+.065*(JitterY-.5))};
}
inline bool Separated(double X,double Y,double QX,double QY){
    const double DX=X-QX,DY=Y-QY;
    return DX*DX+DY*DY>=MinCenterM*MinCenterM;
}
}
