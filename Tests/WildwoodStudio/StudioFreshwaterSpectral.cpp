#include "../../Source/UnwrittenLands/WildwoodStudio/StudioFreshwaterSpectral.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace WildwoodStudio::FreshwaterSpectral;
int main(){
 const auto R=Build(Arm::Reference),L=Build(Arm::Low),M=Build(Arm::Moderate);
 assert(R.Valid&&L.Valid&&M.Valid&&!Build(Arm::Off).Valid&&!Build(Arm::Invalid).Valid);
 assert(R.AddedA440==0.&&L.AddedA440==.15&&M.AddedA440==.4);
 for(unsigned I=0;I<3;++I){
  assert(R.AbsorptionPerCm[I]==OriginalAbsorptionPerM[I]*.01);
  assert(R.ScatteringPerCm[I]==L.ScatteringPerCm[I]&&L.ScatteringPerCm[I]==M.ScatteringPerCm[I]);
  assert(R.AbsorptionPerCm[I]<L.AbsorptionPerCm[I]&&L.AbsorptionPerCm[I]<M.AbsorptionPerCm[I]);
  assert(std::abs(M.AddedAbsorptionPerM[I]/L.AddedAbsorptionPerM[I]-.4/.15)<1.e-12);
 }
 assert(L.AddedAbsorptionPerM[0]<L.AddedAbsorptionPerM[1]&&L.AddedAbsorptionPerM[1]<L.AddedAbsorptionPerM[2]);
 assert(M.AbsorptionPerCm[2]>M.AbsorptionPerCm[0]&&M.AbsorptionPerCm[1]<M.AbsorptionPerCm[0]);
 for(double D:{0.,.493978,.670694,7.537687,15.075374}){
  std::array<double,3> TR,TL,TM;assert(Transmission(R,D,TR)&&Transmission(L,D,TL)&&Transmission(M,D,TM));
  if(D>0.)for(unsigned I=0;I<3;++I)assert(TR[I]>TL[I]&&TL[I]>TM[I]&&TM[I]>0.);
  else for(unsigned I=0;I<3;++I)assert(TR[I]==1.&&TL[I]==1.&&TM[I]==1.);
  if(D==.493978){assert(TM[0]>.80&&TM[1]>.85&&TM[2]>.77);}
  if(D==7.537687){assert(TM[2]<TM[1]*.20&&TR[2]>TR[0]);}
  std::printf("FRESHWATER_PATH actual_depth_or_analytic_path_m=%.6f reference=%.9f,%.9f,%.9f low=%.9f,%.9f,%.9f moderate=%.9f,%.9f,%.9f actual_chemistry=0 actual_radiance=0\n",D,TR[0],TR[1],TR[2],TL[0],TL[1],TL[2],TM[0],TM[1],TM[2]);
 }
 std::array<double,3> T;assert(!Transmission(R,-1.,T)&&!Transmission(R,std::numeric_limits<double>::infinity(),T)&&!Transmission(Build(Arm::Invalid),1.,T));
 std::puts("FRESHWATER_SPECTRAL PASS reference_native=1 additional_absorption_only=1 scattering_unchanged=1 no_native_optical_claim=1");
}
