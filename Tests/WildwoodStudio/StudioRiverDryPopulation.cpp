#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverDryPopulation.h"
#include <cassert>
namespace R=WildwoodStudio::RiverSuccession;
int main(){
 R::QualifiedForm F;F.Id=1;F.Kind=R::Form::GravelSheet;F.Envelope={2.4,2.,.064,true};F.MinX=-1.2;F.MaxX=1.2;F.MinY=-1.;F.MaxY=1.;F.MaxZ=.044;
 F.OwnerReview=F.OpticalReview=F.FullNativeGeometry=F.DrySupportReview=true;
 for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)F.Columns.push_back({i*.35,j*.35,-.02,.04});
 assert(F.Valid());auto G=F;G.Id=2;assert(G.Valid());
 const auto Habitat=[](double,double){R::Context C;C.Valid=true;C.FlowKnown=true;C.Drainage=1.5;C.ChannelDistanceM=2.;C.SignedBend=.6;C.SignedBank=1.2;C.Moisture=.7;C.Exposure=.65;C.Rock=.45;return C;};
 const auto Sample=[](double,double){WildwoodStudio::AdaptiveQuery Q;Q.Valid=true;Q.NZ=1.;Q.HeightM=4.;return Q;};
 const auto Clear=[](double,double,double){return true;};
 unsigned accepted=0;for(unsigned seed=1;seed<30;++seed){
 const auto A=R::PlanDryTile(seed,0,0,{F,G},Habitat,Sample,Clear),B=R::PlanDryTile(seed,0,0,{G,F},Habitat,Sample,Clear);
 assert(A.Seats.size()==B.Seats.size()&&A.Seats.size()<=R::DryTileCap);accepted+=unsigned(A.Seats.size());
 for(std::size_t I=0;I<A.Seats.size();++I){const auto& P=A.Seats[I];const auto& Q=B.Seats[I];assert(P.Id==Q.Id&&P.X==Q.X&&P.Y==Q.Y&&P.Z==Q.Z&&P.Yaw==Q.Yaw&&P.MaxCrest<=.10);assert(P.X-P.Radius>=0.&&P.X+P.Radius<=16.);}
 }
 assert(accepted>0);
 const auto Wet=[](double,double){auto Q=WildwoodStudio::AdaptiveQuery{};Q.Valid=true;Q.Wet=true;Q.DepthM=.05;return Q;};
 assert(R::PlanDryTile(9,0,0,{F},Habitat,Wet,Clear).Seats.empty());
 assert(R::PlanDryTile(9,0,0,{F},Habitat,Sample,[](double,double,double){return false;}).Seats.empty());
 F.OpticalReview=false;assert(!F.Valid()&&R::PlanDryTile(9,0,0,{F},Habitat,Sample,Clear).Seats.empty());
 R::QualifiedForm Open;Open.Id=1;Open.Kind=R::Form::GravelSheet;Open.Envelope={2.85,2.09,.08,true};Open.MinX=-1.425;Open.MaxX=1.425;Open.MinY=-1.045;Open.MaxY=1.045;Open.MaxZ=.04;
 Open.OwnerReview=Open.OpticalReview=Open.FullNativeGeometry=Open.DrySupportReview=true;
 for(int j=0;j<19;++j)for(int i=0;i<19;++i){
  const double x=(i-9)*Open.Envelope.SpanXM/19.,y=(j-9)*Open.Envelope.SpanYM/19.;
  if(x*x/1.8+y*y/.9>1.)continue;const double z=.04*(1.-x*x/1.8-y*y/.9);Open.Columns.push_back({x,y,z,z});
 }
 assert(!Open.Valid());Open.OpenSheetReview=true;assert(Open.Valid());auto Hold=Open;Hold.Id=4;assert(!Hold.Valid());
 unsigned openAccepted=0;
 for(unsigned seed=1;seed<30;++seed){
  const auto A=R::PlanDryTile(seed,0,0,{Open},Habitat,Sample,Clear),B=R::PlanDryTile(seed,0,0,{Open},Habitat,Sample,Clear);
  assert(A.Seats.size()==B.Seats.size()&&A.Seats.size()<=R::DryTileCap);openAccepted+=unsigned(A.Seats.size());
  for(std::size_t I=0;I<A.Seats.size();++I){
   const auto& P=A.Seats[I];const auto& Q=B.Seats[I];
   assert(P.OpenSheet&&P.Id==Q.Id&&P.Z==Q.Z&&P.Yaw==Q.Yaw&&P.XAxis.X==Q.XAxis.X&&P.Normal.Z==1.&&P.MaxCrest<=.10);
   assert(P.X-P.Radius>=0.&&P.X+P.Radius<=16.);
  }
 }
 assert(openAccepted>0);
 assert(R::PlanDryTile(9,0,0,{Open},Habitat,Wet,Clear).Seats.empty());
 assert(R::PlanDryTile(9,0,0,{Open},Habitat,Sample,[](double,double,double){return false;}).Seats.empty());
}
