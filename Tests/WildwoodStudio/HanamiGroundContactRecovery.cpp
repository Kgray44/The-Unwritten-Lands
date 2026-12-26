#include "../../Source/UnwrittenLands/WildwoodStudio/StudioVegetationMotionLaw.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/GroundContact.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::VegetationMotion;
int main(){
 Contact E{{2.,3.},{1.,0.},12.,.53,1.,1};
 assert(RootRecoveryVisual(E,{2.,3.},0.)==0.);
 assert(RootRecoveryVisual(E,{2.,3.},RootAttackS)>.999);
 assert(RootRecoveryVisual(E,{2.25,3.},RootAttackS)<1.);
 assert(RootRecoveryVisual(E,{2.54,3.},RootAttackS)==0.);
 assert(RootRecoveryVisual(E,{2.,3.},RootAttackS+.42)<0.);
 assert(RootRecoveryVisual(E,{2.,3.},RootRecoveryDurationS)==0.);
 assert(RootRecoveryVisual(E,{2.,3.},-1.)==0.);
 E.Id=0;assert(RootRecoveryVisual(E,{2.,3.},RootAttackS)==0.);
 namespace G=Verdant::Zephyr::GroundContact;
 assert(G::MaxMoving==8&&G::MaxPerPlant==2);
 assert(G::RootedPlan(350.,0.,0.,0.,0.).Turn>G::RootedPlan(350.,0.,.8,.3,0.).Turn);
 assert(G::PetalPlan(350.,0.,.8,.3,0.,.5).Duration==0.);
 std::puts("HANAMI_CONTACT_RECOVERY same_existing_pool=1 damped_positive_reverse_zero=1 finite_world_footprint=1 native=0 optical=0");
}
