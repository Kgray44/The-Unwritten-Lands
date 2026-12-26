#pragma once
#include <array>
#include <cmath>
namespace WildwoodStudio::FreshwaterSpectral {
// Experimental relative CDOM absorption on the verified existing native RGB
// medium. Representative wavelengths, not measured lake chemistry or a true
// spectral renderer. All units explicit; the surface BRDF is not modified.
enum class Arm { Off, Invalid, Reference, Low, Moderate };
inline constexpr std::array<double,3> WavelengthNm={650.,550.,450.};
inline constexpr std::array<double,3> OriginalAbsorptionPerM={.33,.16,.11};
inline constexpr std::array<double,3> OriginalScatteringPerM={.012,.038,.044};
inline constexpr double SlopePerNm=.0164;
inline bool Valid(Arm A){return A==Arm::Reference||A==Arm::Low||A==Arm::Moderate;}
inline double AddedA440PerM(Arm A){return A==Arm::Reference?0.:A==Arm::Low?.15:A==Arm::Moderate?.40:-1.;}
struct Profile {bool Valid=false;double AddedA440=0.;std::array<double,3> AddedAbsorptionPerM{},AbsorptionPerCm{},ScatteringPerCm{};};
inline Profile Build(Arm A){
 Profile P;if(!Valid(A))return P;
 P.AddedA440=AddedA440PerM(A);
 for(unsigned I=0;I<3;++I){
  P.AddedAbsorptionPerM[I]=P.AddedA440*std::exp(-SlopePerNm*(WavelengthNm[I]-440.));
  P.AbsorptionPerCm[I]=(OriginalAbsorptionPerM[I]+P.AddedAbsorptionPerM[I])*.01;
  P.ScatteringPerCm[I]=OriginalScatteringPerM[I]*.01;
 }
 P.Valid=true;return P;
}
// Unscattered one-way survival only; not a prediction of actual reflected
// sky, in-scattered light, perceived water color or underwater rendering.
// Physical path length is provided explicitly; no depth tint/grade.
inline bool Transmission(const Profile& P,double PathM,std::array<double,3>& T){
 if(!P.Valid||!std::isfinite(PathM)||PathM<0.)return false;
 for(unsigned I=0;I<3;++I){
  const double A=P.AbsorptionPerCm[I],B=P.ScatteringPerCm[I];
  if(!std::isfinite(A)||!std::isfinite(B)||A<0.||B<0.)return false;
  T[I]=std::exp(-100.*PathM*(A+B));
 }
 return true;
}
}
