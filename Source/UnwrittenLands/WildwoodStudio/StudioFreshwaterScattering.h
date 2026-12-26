#pragma once
#include <array>
#include <cmath>
namespace WildwoodStudio::FreshwaterScattering {
// Representative optical wavelengths; pure molecular freshwater scattering
// (m^-1) from Morel & Prieur 1977 table 1 (650,550,450nm).
// A low explicit particulate hypothesis, not a measured Hanami chemistry,
// uses a bounded total scattering b_p(550)=0.005 m^-1 with exponent 1.
// Do not alter absorption/CDOM, phase, Fresnel, water stage, waves or ground.
inline constexpr std::array<double,3> WavelengthNm={650.,550.,450.};
inline constexpr std::array<double,3> MolecularPerM={.00071,.0015,.0035};
inline constexpr double LowParticle550PerM=.005;
inline constexpr double ParticleSpectralExponent=1.;
inline std::array<double,3> LowPerCm(){
 std::array<double,3> B{};
 for(unsigned I=0;I<3;++I)
  B[I]=.01*(MolecularPerM[I]+LowParticle550PerM*std::pow(550./WavelengthNm[I],ParticleSpectralExponent));
 return B;
}
// Actual UE5.9 SLW analytic integrand factor, not complete scene radiance.
// The actual behind-water scene, phase, Fresnel and incident illumination
// remain independent. The input optical path in this helper is in metres.
inline double ScatteredFraction(double AbsorbPerCm,double ScatterPerCm,double PathM){
 if(!std::isfinite(AbsorbPerCm+ScatterPerCm+PathM)||AbsorbPerCm<0.||ScatterPerCm<0.||PathM<0.)return -1.;
 const double C=AbsorbPerCm+ScatterPerCm;
 return C>0.?ScatterPerCm/C*(-std::expm1(-100.*C*PathM)):0.;
}
}
