#pragma once
#include "StudioWaveAction.h"
namespace WildwoodStudio::WaveActionLinearSeed {
using namespace WaveAction;
// Published Cavaleri & Malanotte-Rizzoli action source as documented in
// NOAA WAVEWATCH III 5.16 eqs 2.145-147. No reproduction of implementation
// code; SI conversion into our finite physical energy bins is explicit.
inline constexpr std::uint64_t ResearchId=0x434d525f4c4e3101ull;
inline double DeltaK(int B){
    const auto L=[](int I){return std::log(2.*Pi/Wavelength[std::size_t(I)]);};
    const double Hi=B==0?L(0)+.5*(L(0)-L(1)):.5*(L(B-1)+L(B));
    const double Lo=B==Bands-1?L(Bands-1)-.5*(L(Bands-2)-L(Bands-1)):.5*(L(B)+L(B+1));
    return std::exp(Hi)-std::exp(Lo);
}
// Published source is derivative of elevation-action density (m^3 per
// k-direction unit), not actual J/m²/s. Midpoint directional bin.
inline double DensityRate(int I,double Ustar,double WX,double WY){
    if(I<0||I>=Bins||!In(Ustar,0.,1.)||!Finite(WX)||!Finite(WY))return 0.;
    const double U=std::hypot(WX,WY);if(U<.01||Ustar==0.)return 0.;
    const double Cos=(WX*std::cos(Angle(I))+WY*std::sin(Angle(I)))/U;
    const double Along=std::max(0.,Ustar*Cos);
    const double High=Omega(0),Pm=G/(28.*Ustar);
    // Published default PM factor 1 and represented upper-frequency factor
    // .5; radial angular-frequency units throughout.
    const double Filt=std::min(std::max(Pm,.5*High),2.*High);
    const double Ratio=Omega(I)/Filt;
    const double Filter=Ratio>=.5?std::exp(-std::pow(Ratio,-4.)):0.;
    return 80.*(RhoA/RhoW)*(RhoA/RhoW)/(G*G*K(I))*Along*Along*Along*Along*Filter;
}
inline double PhysicalSeedRate(int I,double Ustar,double WX,double WY){
    if(I<0||I>=Bins)return 0.;
    const double Q=K(I);
    // Integrate density over Δk Δθ -> η-action rate, multiply by
    // frequency and physical stiffness (ρg+σk²) -> W/m² per bin.
    return DensityRate(I,Ustar,WX,WY)*DeltaK(Band(I))*(2.*Pi/Directions)*Omega(I)*(RhoW*G+Sigma*Q*Q);
}
inline std::optional<Spectrum> FromWind(const Wind& W){
    if(!W.Valid||!In(std::hypot(W.WX,W.WY),0.,10.)||!In(W.FetchM,0.,24.))return {};
    Spectrum Out{};if(W.FetchM<.5)return Out;
    const auto U=FrictionVelocity(std::hypot(W.WX,W.WY));if(!U)return {};
    for(int I=0;I<Bins;++I)Out[std::size_t(I)]=PhysicalSeedRate(I,*U,W.WX,W.WY);
    return Out;
}
}
