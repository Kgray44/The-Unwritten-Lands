#include "WildwoodStudio/HanamiPNGrass12Wind.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio::HanamiPNGrass12Wind;
int main(){
 W::Law L;assert(!W::Map(L,3.,1.,0.).Valid);
 L={true,true,true,1.,0.,1.,.25,4.}; // synthetic only: NOT actual PN graph constants
 auto E=W::Map(L,3.,0.,0.);assert(E.Valid&&E.Direction==0.&&E.Strength==.75);
 auto N=W::Map(L,0.,3.,0.);assert(N.Valid&&std::abs(N.Direction-.25)<1.e-12&&N.Strength==.75);
 auto C=W::Map(L,0.,0.,N.Direction);assert(C.Valid&&C.Strength==0.&&C.Direction==N.Direction);
 assert(!W::Map(L,5.,0.,0.).Valid);
 W::MotionEvidence M;assert(!W::AdmitProduction(M));M={true,true,true,true,true,true,true,2,12,4,.1,.5};assert(W::AdmitProduction(M));M.MaxRootDisplacementCm=.3;assert(!W::AdmitProduction(M));
 std::puts("PASS synthetic reviewed graph-law conversion and actual motion admission gate; native PN constants and GPU NOT_RUN");
}
