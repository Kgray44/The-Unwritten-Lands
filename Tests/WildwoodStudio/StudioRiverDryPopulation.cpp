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
}
