#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiOuterCanopyLOD.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::HanamiOuterCanopyLOD;
int main(){
 LOD A{0,3500,6000,2,2,{900.,900.,720.},{890.,885.,710.},true,true};
 assert(GeometryCandidate(A));
 auto Trunk=A;Trunk.CoveredSlots=1;assert(!GeometryCandidate(Trunk));
 auto Low=A;Low.FallbackSpan[0]=100.;assert(!GeometryCandidate(Low));
 auto NoCPU=A;NoCPU.CPUPositions=false;assert(!GeometryCandidate(NoCPU));
 Proof P;assert(!Qualified(A,P));
 P={true,true,true,true,true,true,true,true,true,true,true,true};assert(Qualified(A,P));
 P.RayShadow=false;assert(!Qualified(A,P));P.RayShadow=true;P.RealBranchMotion=false;assert(!Qualified(A,P));
 assert(!Qualified(Trunk,P));
 std::puts("OUTER_CANOPY_LOD_POLICY_PASS no_native_or_optical=1 author_source_only=1");
}
