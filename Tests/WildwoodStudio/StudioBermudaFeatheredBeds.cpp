#include "WildwoodStudio/BermudaFeatheredBeds.h"
#include "BermudaPrivateFeatheredFixture.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
namespace F=Ecology::BermudaFeatheredBeds;
namespace M=Ecology::BermudaMicroPatch;
namespace O=Ecology::BermudaOrganicBeds;
int main(){
 const auto D=ExactBermudaFeatheredParts();assert(F::Valid(D));
 auto Invalid=D;Invalid.Mesh[0].Roots.push_back(Invalid.Mesh[0].Roots.front());assert(!F::Valid(Invalid));
 auto Repeat=D;Repeat.Mesh[1]=Repeat.Mesh[0];Repeat.Mesh[1].Variant=1;assert(!F::Valid(Repeat));
 for(unsigned I=0;I<12;++I)assert(F::ValidPart(D.Mesh[I]));
 assert(F::Variant(.001,0)<3&&F::Variant(.12,0)>=3&&F::Variant(.12,0)<8&&F::Variant(.35,0)>=8);
 auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
 auto Sun=[](double,double,const ForestArt::Site&){return .97;};auto Shade=[](double,double,const ForestArt::Site&){return .30;};auto Patch=[](double,double){return .95;};auto Clear=[](double,double,double){return true;};
 auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};auto Block=[](double,double,double){return false;};
 auto NoRoot=[](double,double,double R){assert(R==.004);return false;};
 const auto A=F::Build(0,0,123,D,true,Flat,Sun,Patch,Clear,Clear);const auto B=F::Build(-1,0,123,D,true,Flat,Sun,Patch,Clear,Clear);const auto Replay=F::Build(0,0,123,D,true,Flat,Sun,Patch,Clear,Clear);
 assert(!A.Placement.Seats.empty()&&A.Placement.Seats.size()==Replay.Placement.Seats.size()&&A.AdmittedByClass[2]>0);
 assert(F::Build(0,0,123,D,true,Flat,Shade,Patch,Clear,Clear).Placement.Seats.empty());
 assert(F::Build(0,0,123,D,true,Wet,Sun,Patch,Clear,Clear).Placement.Seats.empty());
 assert(F::Build(0,0,123,D,true,Flat,Sun,Patch,Block,Clear).Placement.Seats.empty());
 assert(F::Build(0,0,123,D,true,Flat,Sun,Patch,Clear,NoRoot).Placement.Seats.empty());
 O::RootIndex Roots;unsigned Units=0;
 for(const auto* Plan:{&A,&B}){
  const auto& P=Plan->Placement;assert(P.Submitted.Units<=M::TileUnits&&P.Submitted.Roots<=M::TileRoots&&P.Submitted.Triangles<=M::TileTriangles);
  assert(P.Considered==P.HabitatRejected+P.FitRejected+P.ClearanceRejected+P.BudgetRejected+P.Seats.size());
  assert(P.Seats.size()==Plan->AdmittedByClass[0]+Plan->AdmittedByClass[1]+Plan->AdmittedByClass[2]);
  for(const auto& S:P.Seats){const auto Points=O::RootPoints(S,D.Mesh[S.Variant]);assert(Points.size()==2*S.Roots&&Roots.Clears(Points));Roots.Add(Points);++Units;}
 }
 for(std::size_t I=0;I<A.Placement.Seats.size();++I)assert(A.Placement.Seats[I].Pose.Id==Replay.Placement.Seats[I].Pose.Id);
 std::cout<<"Synthetic terrain with actual 12 native alternative roots only: admitted "<<Units<<"; sunny dense "<<A.AdmittedByClass[2]<<"\n";
}
