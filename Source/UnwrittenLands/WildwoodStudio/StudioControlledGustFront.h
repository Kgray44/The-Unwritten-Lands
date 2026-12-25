#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::ControlledGustFront {
// Explicit experimental scenario only: one seeded, finite, translating
// gust input envelope, not a fluid simulation or predicted boat load.
inline constexpr std::uint32_t Seed=0x4d83a21bu;
inline constexpr double Ux=3./3.162277660168379332,Uy=1./3.162277660168379332;
inline constexpr double Advection=3.162277660168379332; // measured prescribed mean m/s
inline constexpr double LengthM=12.,HalfWidthM=24.,EdgeM=2.;
// Separate controlled weather input: 3.162 m/s ambient to 5.692 m/s
// unsheltered at full envelope. No material or phase amplitude gain.
inline constexpr double StrongFraction=.80;
inline double Smooth(double X){X=std::clamp(X,0.,1.);return X*X*(3.-2.*X);}
inline double AcrossCenter(std::uint32_t S){return (double((S>>16)&255u)/255.-.5)*4.;}
inline double Envelope(double X,double Y,double Age,std::uint32_t S=Seed){
    if(!std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(Age)||Age<0.||Age>24.)return 0.;
    // Absolute world origin; station selection and camera do not enter.
    const double Behind=Advection*Age-(X*Ux+Y*Uy);
    const double Across=-X*Uy+Y*Ux-AcrossCenter(S);
    const double Transverse=Smooth((HalfWidthM-std::abs(Across))/4.);
    return Smooth(Behind/EdgeM)*Smooth((LengthM-Behind)/EdgeM)*Transverse*Smooth((24.-Age)/2.);
}
}
