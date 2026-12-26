#include "../../Source/UnwrittenLands/WildwoodStudio/StudioFreshwaterScattering.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioFreshwaterSpectral.h"
#include <cassert>
#include <iostream>
namespace F=WildwoodStudio::FreshwaterScattering;
namespace S=WildwoodStudio::FreshwaterSpectral;
int main(){
 const auto A=S::Build(S::Arm::Low);const auto B=F::LowPerCm();
 assert(A.Valid);
 const std::array<double,3> Depth={.1,2.,15.};
 for(unsigned I=0;I<3;++I){
  assert(B[I]>.01*F::MolecularPerM[I]&&B[I]<A.ScatteringPerCm[I]);
  assert(F::ScatteredFraction(A.AbsorptionPerCm[I],B[I],0.)==0.);
  double Previous=0.;
  for(double H:Depth){
   const double Candidate=F::ScatteredFraction(A.AbsorptionPerCm[I],B[I],H);
   const double Existing=F::ScatteredFraction(A.AbsorptionPerCm[I],A.ScatteringPerCm[I],H);
   assert(Candidate>Previous&&Candidate<Existing&&Existing<1.);
   Previous=Candidate;
   std::cout<<"FRESHWATER_SCATTER near_deep_path_m="<<H<<" channel="<<I<<" old="<<Existing<<" candidate="<<Candidate<<" b_cm="<<B[I]<<" unchanged_a_cm="<<A.AbsorptionPerCm[I]<<"\n";
  }
 }
 assert(F::ScatteredFraction(.01,.01,-1.)<0.);
 std::cout<<"FRESHWATER_SCATTER_SOURCE_PASS actual_render=0 measured_chemistry=0\n";
}
