#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiWildGrassPlan.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::HanamiWildGrass;
int main(){
 const unsigned medium=PrimaryMediumReserve(200,19);assert(medium==10);
 assert(PrimaryMediumReserve(850,19)==StableMedium.Units&&9u*StableNear.Units+16u*medium<MaxUnits);
 // 4e24 Raised actual primary cap reconstructed from event ledger minus
 // two retired medium events: near 1190, remaining registered primary90.
 std::array<unsigned,9> near{240,166,31,240,240,38,175,30,30};
 unsigned used=90;for(const auto n:near)used+=n;assert(used==1280);
 unsigned missing=5u*medium;assert(PrimaryAvailable(used,missing)==0&&RequiredPrimaryRebalance(used,missing)==50);
 const unsigned resized=RebalancedNearLimit(near[0],RequiredPrimaryRebalance(used,missing));assert(resized==190);
 used-=near[0]-resized;near[0]=resized;
 for(unsigned i=0;i<5;++i){missing-=medium;assert(PrimaryAvailable(used,missing)>=medium);used+=medium;assert(used<=MaxUnits);}
 assert(missing==0&&used==MaxUnits&&RequiredPrimaryRebalance(used,0)==0);
 // Focus transition may require a previously absent near baseline. One
 // tile cannot lose below baseline; a second deterministic replan makes
 // the remaining reserve available. No primary cap increase or fake ready.
 missing=StableNear.Units;unsigned deficit=RequiredPrimaryRebalance(used,missing);assert(deficit==96);
 const unsigned first=RebalancedNearLimit(near[0],deficit);assert(first==StableNear.Units);
 used-=near[0]-first;near[0]=first;deficit=RequiredPrimaryRebalance(used,missing);assert(deficit==2);
 const unsigned second=RebalancedNearLimit(near[3],deficit);assert(second==238);
 used-=near[3]-second;near[3]=second;assert(PrimaryAvailable(used,0)==96);used+=missing;assert(used==MaxUnits);
 assert(PrimaryAvailable(MaxUnits,1)==0&&RebalancedNearLimit(StableNear.Units,100)==StableNear.Units);
 std::printf("HANAMI_PRIMARY_RING_BUDGET source_actual_primary_cap=1280 medium_reserve=%u initial_missing=5 initial_real_reseat_limit=%u settled=25 focus_transition_reseat=%u,%u cap_unchanged=1 fake_ready=0 native=0\n",medium,resized,first,second);
}
