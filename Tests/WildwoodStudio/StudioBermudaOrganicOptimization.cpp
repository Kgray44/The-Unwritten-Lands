#include "WildwoodStudio/BermudaOrganicBeds.h"
#include "BermudaOrganicBedsReference.h" // exact 8be0 source namespace/include-only private fixture
#include "BermudaPrivateMicroPatchFixture.h"
#include <cassert>
#include <iostream>
using namespace WildwoodStudio;
namespace O=Ecology::BermudaOrganicBeds;
namespace Old=Ecology::BermudaOrganicBedsReference;
int main(){
 const auto D=ExactBermudaMicroParts();assert(Ecology::BermudaMicroPatch::Valid(D));
 auto Sample=[](double X,double Y){ForestArt::Site H;H.Valid=true;H.HeightM=1.+.02*X+.01*Y;H.Moisture=.8;H.RockPotential=.05;H.DrainageDistanceM=20.;H.NormalZ=1./std::sqrt(1.0005);H.NormalX=-.02*H.NormalZ;H.NormalY=-.01*H.NormalZ;H.Slope=std::hypot(.02,.01);return H;};
 auto Light=[](double X,double Y,const ForestArt::Site&){return .70+.25*ForestArt::Region(X,Y,4.,123,7);};auto Patch=[](double,double){return .95;};auto Clear=[](double,double,double){return true;};
 unsigned sampleUnits=0;
 for(int X:{-1,0,1}){
  const auto A=O::Build(X,0,120,D,true,Sample,Light,Patch,Clear,Clear);
  const auto B=Old::Build(X,0,120,D,true,Sample,Light,Patch,Clear,Clear);
  const auto& P=A.Placement;const auto& Q=B.Placement;
  assert(P.Considered==Q.Considered&&P.HabitatRejected==Q.HabitatRejected&&P.FitRejected==Q.FitRejected&&P.ClearanceRejected==Q.ClearanceRejected&&P.BudgetRejected==Q.BudgetRejected&&P.Submitted.Units==Q.Submitted.Units&&P.Submitted.Roots==Q.Submitted.Roots&&P.Submitted.Triangles==Q.Submitted.Triangles&&P.Seats.size()==Q.Seats.size());
  assert(A.HardHabitatRejected==B.HardHabitatRejected&&A.BedFieldRejected==B.BedFieldRejected&&A.SameSpeciesRootRejected==B.SameSpeciesRootRejected);
  for(std::size_t I=0;I<P.Seats.size();++I){const auto& U=P.Seats[I];const auto& V=Q.Seats[I];assert(U.Pose.Id==V.Pose.Id&&U.Pose.X==V.Pose.X&&U.Pose.Y==V.Pose.Y&&U.Pose.Z==V.Pose.Z&&U.Pose.Yaw==V.Pose.Yaw&&U.Pose.MaxResidualM==V.Pose.MaxResidualM&&U.Variant==V.Variant);}
  sampleUnits+=unsigned(P.Seats.size());
 }
 std::vector<ForestArt::Placement> Plants;ForestArt::CrownMetrics Metrics;
 for(unsigned I=0;I<unsigned(ForestArt::Role::Count);++I)Metrics.Scans[I][0]={.4,.7,.3};
 for(unsigned I=0;I<1800;++I){ForestArt::Placement P;P.Kind=ForestArt::Role(I%unsigned(ForestArt::Role::Count));P.X=40.*(ForestArt::Unit(I^3ull)-.5);P.Y=40.*(ForestArt::Unit(I^4ull)-.5);P.HeelRadiusM=.05+.4*ForestArt::Unit(I^5ull);P.Scale=.7+ForestArt::Unit(I^6ull);P.HalfLengthM=.6*ForestArt::Unit(I^7ull);P.HalfWidthM=.2*ForestArt::Unit(I^8ull);Plants.push_back(P);}
 O::CanonicalClearanceIndex Index(Plants,Metrics,.2,true);O::CanonicalClearanceIndex Off(Plants,Metrics,.2,false);
 const auto Blocks=[&](const ForestArt::Placement& P,double X,double Y,double R){const double Dist=std::hypot(X-P.X,Y-P.Y);if(ForestArt::Mature(P.Kind)||ForestArt::Young(P.Kind))return Dist<R+P.HeelRadiusM+.15;
  double Foot=P.HeelRadiusM;if(const auto* A=Metrics.Scan(P.Kind,P.Variant))Foot=std::max(Foot,.5*std::hypot(A->WidthM,A->DepthM)*P.Scale);Foot=std::max(Foot,std::hypot(P.HalfLengthM,P.HalfWidthM));return Dist<R+Foot+.025;};
 std::size_t scanned=0;
 for(unsigned I=0;I<1000;++I){const double X=40.*(ForestArt::Unit(I^81ull)-.5),Y=40.*(ForestArt::Unit(I^91ull)-.5),R=.1+.1*ForestArt::Unit(I^101ull);std::vector<std::size_t> A,B;
  for(const auto J:Off.Query(X,Y,R))if(Blocks(Plants[J],X,Y,R))A.push_back(J);
  const auto& Candidates=Index.Query(X,Y,R);scanned+=Candidates.size();
  assert(std::is_sorted(Candidates.begin(),Candidates.end()));for(const auto J:Candidates)if(Blocks(Plants[J],X,Y,R))B.push_back(J);
  assert(A==B);
 }
 assert(scanned<1800000);assert(sampleUnits>0);std::cout<<"SYNTHETIC exact old/new root plan equality "<<sampleUnits<<" units, ordered canonical broad-phase "<<scanned<<" versus 1800000 candidate visits\n";
}
