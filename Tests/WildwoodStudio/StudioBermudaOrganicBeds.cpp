#include "WildwoodStudio/BermudaOrganicBeds.h"
#include "BermudaPrivateMicroPatchFixture.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
namespace O=Ecology::BermudaOrganicBeds;
namespace M=Ecology::BermudaMicroPatch;
int main(){
 const auto Data=ExactBermudaMicroParts();assert(M::Valid(Data));
 auto Flat=[](double,double){ForestArt::Site H;H.Valid=true;H.HeightM=1.;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;return H;};
 auto Shade=[](double,double,const ForestArt::Site&){return .30;};auto Sun=[](double,double,const ForestArt::Site&){return .97;};auto Fringe=[](double X,double Y,const ForestArt::Site&){return X>5.&&X<7.&&Y>5.&&Y<7.?.67:.30;};
 auto Patch=[](double,double){return .95;};auto Clear=[](double,double,double){return true;};auto Wet=[&](double X,double Y){auto H=Flat(X,Y);H.Wet=true;return H;};
 assert(!O::InBed(0.,0.));assert(O::InBed(.403,.99));assert(!O::InBed(.04,.2));
 O::RootIndex Roots;assert(Roots.Clears({{0.,0.}}));Roots.Add({{0.,0.}});assert(!Roots.Clears({{.0079,0.}})&&Roots.Clears({{.0081,0.}}));assert(!Roots.Clears({{-.007,0.}}));
 auto Deep=O::Build(0,0,120,Data,true,Flat,Shade,Patch,Clear,Clear);assert(Deep.Placement.Seats.empty()&&Deep.HardHabitatRejected==Deep.Placement.Considered);
 auto W=O::Build(0,0,120,Data,true,Wet,Sun,Patch,Clear,Clear);assert(W.Placement.Seats.empty()&&W.HardHabitatRejected==W.Placement.Considered);
 auto S=O::Build(0,0,120,Data,true,Flat,Fringe,Patch,Clear,Clear);auto A=O::Build(0,0,120,Data,true,Flat,Sun,Patch,Clear,Clear);
 assert(A.Placement.Seats.size()>S.Placement.Seats.size()&&!A.Placement.Seats.empty());assert(A.Placement.Submitted.Units<=M::TileUnits&&A.Placement.Submitted.Triangles<=M::TileTriangles&&A.Placement.Submitted.Roots<=M::TileRoots);
 assert(A.Placement.Considered==A.Placement.HabitatRejected+A.Placement.FitRejected+A.Placement.ClearanceRejected+A.Placement.BudgetRejected+A.Placement.Seats.size());
 assert(A.Placement.HabitatRejected==A.HardHabitatRejected+A.BedFieldRejected);
 auto NoCanonical=[](double,double,double){return false;};auto Rejected=O::Build(0,0,120,Data,true,Flat,Sun,Patch,NoCanonical,Clear);assert(Rejected.Placement.Seats.empty()&&Rejected.Placement.ClearanceRejected>0);
 auto NoRoot=[](double,double,double Radius){assert(Radius==.004);return false;};auto Heel=O::Build(0,0,120,Data,true,Flat,Sun,Patch,Clear,NoRoot);assert(Heel.Placement.Seats.empty()&&Heel.Placement.ClearanceRejected>0);
 auto Replay=O::Build(0,0,120,Data,true,Flat,Sun,Patch,Clear,Clear);assert(Replay.Placement.Seats.size()==A.Placement.Seats.size());
 auto B=O::Build(-1,0,120,Data,true,Flat,Sun,Patch,Clear,Clear);
 O::RootIndex ActualPair;double nearest=1.e9;
 for(std::size_t I=0;I<A.Placement.Seats.size();++I){const auto& U=A.Placement.Seats[I];assert(U.Pose.Id==Replay.Placement.Seats[I].Pose.Id&&U.Pose.X==Replay.Placement.Seats[I].Pose.X);
  const auto Points=O::RootPoints(U,Data.Part[U.Variant]);assert(Points.size()==2*U.Roots&&ActualPair.Clears(Points));ActualPair.Add(Points);
  for(std::size_t J=0;J<I;++J)nearest=std::min(nearest,std::hypot(U.Pose.X-A.Placement.Seats[J].Pose.X,U.Pose.Y-A.Placement.Seats[J].Pose.Y));
 }
 for(const auto& U:B.Placement.Seats){const auto Points=O::RootPoints(U,Data.Part[U.Variant]);assert(ActualPair.Clears(Points));ActualPair.Add(Points);}
 assert(nearest<.39); // overlapping blade envelopes permitted only with actual root separation
 std::cout<<"SYNTHETIC terrain exact native roots only: exposed units "<<A.Placement.Seats.size()<<" fringe "<<S.Placement.Seats.size()<<" shade "<<Deep.Placement.Seats.size()<<" nearest "<<nearest<<"\n";
}
