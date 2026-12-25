#include "../../Source/UnwrittenLands/WildwoodStudio/PveGapPilot.h"
#include <array>
#include <cassert>
int main()
{
    using namespace WildwoodStudio;using namespace PveGapPilot;
    SiteEvidence a{};a.GridX=-18;a.GridY=31;a.Yaw=.4;a.ArrivalDistanceM=60.;a.DryRootRadiusM=.7;a.RootSeatErrorM=.002;
    a.NearestCanopyEdgeM=8.;a.NearestPhysicalObstacleM=2.;a.NearestRouteM=4.;a.CompleteHaloActual=a.FootprintSupportActual=a.CanonicalIdUnoccupied=true;
    a.Terrain.Valid=true;a.Terrain.HeightM=8.8;a.Terrain.Slope=.1;a.Terrain.Moisture=.55;a.Terrain.Exposure=.45;a.Terrain.CanopyPotential=.5;a.Terrain.DrainageDistanceM=8.;
    auto b=a;b.GridX=-17;auto wet=b;wet.GridX=-16;wet.Terrain.Wet=true;
    const std::array candidates{a,b,wet};const std::array reversed{wet,b,a};
    const auto g=Select(123,candidates);assert(g.Found&&g.Id==Select(123,reversed).Id&&g.Id!=StableId(123,wet.GridX,wet.GridY));
    assert(g.Id!=Select(124,candidates).Id);assert(!Select(123,std::array{a,a}).Found);
    auto rejected=a;rejected.NearestCanopyEdgeM=6.;assert(!Eligible(rejected));rejected=a;rejected.CompleteHaloActual=false;assert(!Eligible(rejected));
    rejected=a;rejected.NearestRouteM=2.;assert(!Eligible(rejected));rejected=a;rejected.CanonicalIdUnoccupied=false;assert(!Eligible(rejected));
    rejected=a;rejected.Terrain.Channel=true;assert(!Eligible(rejected));rejected=a;rejected.RootSeatErrorM=.02;assert(!Eligible(rejected));
    WindBudget::Cost c;for(unsigned i=0;i<8;++i)assert(c.Add(800,8));
    Approval approval{true,true,true,true,false,true,123,g.Id};assert(!Admit(approval,candidates,c)); // measured trunk alone cannot authorize collision
    approval.NativeColliderAndSeatReviewed=true;assert(Admit(approval,candidates,c));approval.IndependentStudio=false;assert(!Admit(approval,candidates,c));
}

