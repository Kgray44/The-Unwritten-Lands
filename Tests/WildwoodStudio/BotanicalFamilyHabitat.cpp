#include "../../Source/UnwrittenLands/WildwoodStudio/BotanicalFamilyHabitat.h"
#include <cassert>
#include <cstdio>
namespace B=WildwoodStudio::BotanicalFamily;
int main(){
 B::Site dry{true,false,false,false,0.,.08,.62,.30,.38,.55,.15,8.};
 unsigned source=0;
 for(const auto& f:B::Forms){
  B::Certificate c;assert(!B::SourceQualified(f,c)&&B::PrivateCandidate(f,c,dry).MaxPerTile==0);
  c.Kind=f.Kind;c.Variant=f.Variant;c.Bones=f.BoneCount;c.ExactSource=c.FreshGraph=c.ActualProvider=c.ActualAssembledBounds=true;
  c.RootSourceEnvelope=c.ActualTestFloor=c.PrivateReviewed=true;c.NativeWidth=1.;c.NativeDepth=1.;c.NativeHeight=2.;c.RootReserve=.2;
  c.VisibleMotion=B::Motion::LeafContextOnly;c.CollisionAgreesWithWood=c.NoCollisionNoNav=true;
  assert(!B::SourceQualified(f,c));
  c.VisibleMotion=f.Role==B::Guild::SingleFrond?B::Motion::ProgressiveFrond:B::Motion::IndependentWood;
  assert(B::SourceQualified(f,c)&&!B::ActualWorldQualified(f,c));++source;
  auto trial=B::PrivateCandidate(f,c,dry);assert(trial.Scale==1.&&trial.MaxPerTile>0);
  assert(trial.Physical==(f.Role!=B::Guild::SingleFrond));
  auto wet=dry;wet.WaterDepth=.01;assert(B::Habitat(f,wet)==0.);
  auto reserved=dry;reserved.ReservedRoute=true;assert(B::Habitat(f,reserved)==0.);
  auto wrong=c;wrong.Bones++;assert(!B::SourceQualified(f,wrong));
  c.ActualWorldSeat=c.ActualIndependentContact=true;assert(B::ActualWorldQualified(f,c));
 }
 assert(source==17);
 auto dark=dry;dark.GroundLight=.16;dark.CanopyLight=.23;
 assert(B::Habitat(*B::Find(B::Family::Bracken,0),dark)>0.);
 assert(B::Habitat(*B::Find(B::Family::Hazel,0),dark)>0.);
 assert(B::Habitat(*B::Find(B::Family::Oak,3),dark)==0.);
 auto inland=dry;inland.DrainageDistance=40.;
 assert(B::Habitat(*B::Find(B::Family::Willow,3),inland)==0.);
 assert(B::Habitat(*B::Find(B::Family::Hazel,0),inland)>0.);
 std::printf("17 independent family form habitat and fail-closed certificate contracts; synthetic only\n");
}
