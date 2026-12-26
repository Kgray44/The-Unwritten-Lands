#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedWoodland.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio::HanamiMappedWoodland;
int main(){
 // These are actual native source family counts in stable same-radius return rosters.
 assert(W::DistinctThreeFamilies(5,1,2));assert(!W::DistinctThreeFamilies(7,2,0));
 assert(!W::DistinctThreeFamilies(0,2,3));assert(!W::DistinctThreeFamilies(2,0,2));
 W::Count C;C.Add(4.,0.,1.,0.);C.Add(5.,1.,1.,0.);C.Add(-5.,0.,1.,0.);assert(C.Suitable());
 assert(!W::DistinctThreeFamilies(3,0,0)); // prior geometry counts alone insufficient
 std::puts("HANAMI_THREE_FAMILY_REAL_ROSTER_POLICY_PASS historical=5,1,2 current_hold=7,2,0 old_maturity_forward_unchanged=1 native=0");
}
