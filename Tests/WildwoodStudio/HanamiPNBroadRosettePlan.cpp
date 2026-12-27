#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiPNBroadRosettePlan.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;namespace BR=WildwoodStudio::HanamiPNBroadRosette;namespace W=WildwoodStudio::HanamiWildGrass;namespace G=WildwoodStudio::Ecology::AuthoredGrassFamily;
// Synthetic root geometry exercises budget, signed determinism and policy;
// native exact authored root coordinates and actual optical remain private.
static W::Source Source(unsigned V){W::Source S;auto& D=S.Data;D.Id=0x426f7461+V;D.Kind=G::Family::ProjectNaturePivot;D.Use=G::Role::Shade;D.Mode=G::Wind::PivotHierarchy;D.NativeWidthM=BR::Dims[V][0];D.NativeDepthM=BR::Dims[V][1];D.NativeHeightM=BR::Dims[V][2];D.NativeRadiusM=.34;D.ProjectedUnionM2=BR::AlphaProjection[V];D.NativeTriangles=BR::Tris[V];D.ExactPackageClosure=D.NativeGeometryReadback=D.RootRosterVerified=D.ProjectionMeasured=D.AuthoredMaterialReadback=D.OriginalWindMetadataPreserved=D.BindingToLivingAirReviewed=true;D.Habitat={{.12,.62},{.32,.92},{0.,1.},.32,.94,.48,1.8,true};S.Fallback=D.NativeTriangles;
 for(unsigned I=0;I<BR::Endpoints[V];++I){const double T=2.*A::Pi*I/BR::Endpoints[V];D.Roots.push_back({.014*std::cos(T),.014*std::sin(T),-.002});S.Emergence.push_back({.024*std::cos(T),.024*std::sin(T),.025});}return S;}
static A::Site Habitat(double X,double Y){A::Site H;H.Valid=H.Biome.Active=true;H.HeightM=.02*X+.01*Y;H.NormalX=-.019995;H.NormalY=-.0099975;H.NormalZ=.99975;H.Slope=.02236;H.Moisture=.72;H.Exposure=.23;H.RockPotential=.1;H.DrainageDistanceM=8.;H.Biome.HanamiFloor=.80;return H;}
int main(){const auto S=std::vector<W::Source>{Source(0),Source(1)};assert(BR::Valid(S[0],0)&&BR::Valid(S[1],1));A::CrownMetrics M;M.Scans[unsigned(A::Role::Yoshino)][0]={8.,8.,6.8};std::vector<A::Placement> Crowns;
 for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){A::Placement C;C.Id=unsigned((X+2)*5+Y+3);C.Kind=A::Role::Yoshino;C.X=-8.+X*5.;C.Y=-8.+Y*5.;C.Scale=1.;Crowns.push_back(C);}
 const auto Light=[](double,double,const A::Site&){return .33;};const auto Clear=[](double,double,double){return true;};const W::Budget Existing{1200,4000,200000,200000};const W::Budget Limit{1300,5100,225500,225500};W::Plan P,Q;
 auto R=BR::Append(-1,-1,17,S,0,P,Existing,Limit,M,Crowns,Habitat,Light,Clear,Clear);auto T=BR::Append(-1,-1,17,S,0,Q,Existing,Limit,M,Crowns,Habitat,Light,Clear,Clear);assert(R.Valid&&T.Valid&&P.Seats.size()>10&&P.Seats.size()==Q.Seats.size()&&P.Cost.Units==P.Seats.size()&&P.Cost.Units<=BR::MaxUnits&&P.Cost.Roots<=BR::MaxRootPairs&&P.Cost.Source<=BR::MaxTriangles&&P.SourceProjection>1.);
 for(std::size_t I=0;I<P.Seats.size();++I){const auto& A0=P.Seats[I].Pose;const auto& B0=Q.Seats[I].Pose;assert(A0.Id==B0.Id&&A0.X==B0.X&&A0.Y==B0.Y&&A0.Z==B0.Z&&A0.SourceId==B0.SourceId);assert(A0.X>=-15.8&&A0.X<=-.2&&A0.Y>=-15.8&&A0.Y<=-.2);for(std::size_t J=0;J<I;++J)assert(std::hypot(A0.X-P.Seats[J].Pose.X,A0.Y-P.Seats[J].Pose.Y)>=BR::MinCenterM-1.e-8);}
 for(unsigned Case=0;Case<4;++Case){W::Plan H;const auto Sample=[Case](double X,double Y){auto X0=Habitat(X,Y);if(Case==0){X0.Wet=true;X0.WaterDepthM=.05;}if(Case==1)X0.Exposure=.9;if(Case==2)X0.Slope=.6;if(Case==3)X0.Biome.HanamiFloor=0.;return X0;};assert(BR::Append(-1,-1,17,S,0,H,Existing,Limit,M,Crowns,Sample,Light,Clear,Clear).Valid&&H.Seats.empty());}
 W::Plan Open,NoParent,NoBudget;const auto Sun=[](double,double,const A::Site&){return .90;};assert(BR::Append(-1,-1,17,S,0,Open,Existing,Limit,M,Crowns,Habitat,Sun,Clear,Clear).Valid&&Open.Seats.empty());assert(BR::Append(-1,-1,17,S,0,NoParent,Existing,Limit,M,{},Habitat,Light,Clear,Clear).Valid&&NoParent.Seats.empty());assert(BR::Append(-1,-1,17,S,0,NoBudget,Existing,Existing,M,Crowns,Habitat,Light,Clear,Clear).Valid&&NoBudget.Seats.empty());
 W::Plan Single,Wrong;const auto Only05=std::vector<W::Source>{Source(0)},Only04=std::vector<W::Source>{Source(1)};assert(BR::Append(-1,-1,17,Only05,0,Single,Existing,Limit,M,Crowns,Habitat,Light,Clear,Clear).Valid&&Single.Seats.size()>10&&Single.Cost.Roots==Single.Seats.size()*BR::Endpoints[0]&&Single.Cost.Source==Single.Seats.size()*BR::Tris[0]);for(const auto& Seat:Single.Seats)assert(Seat.SourceIndex==0&&Seat.Pose.SourceId==Only05[0].Data.Id);assert(!BR::Append(-1,-1,17,Only04,0,Wrong,Existing,Limit,M,Crowns,Habitat,Light,Clear,Clear).Valid&&Wrong.Seats.empty());
 // Actual S02 mixed tiles logged 116 and 82 open cells. This synthetic
 // half-open analogue proves explicit disjoint per-cell scope, not terrain positivity.
 for(unsigned OpenCells:{116u,82u}){
  W::Plan Mixed,Repeat;Mixed.OpenAreaEligibleCells=Repeat.OpenAreaEligibleCells=OpenCells;
  for(unsigned I=0;I<OpenCells;++I)Mixed.OpenAreaCellGoals[I]=Repeat.OpenAreaCellGoals[I]=.15;
  const auto MixedSun=[&](double X,double Y,const A::Site&){return BR::LocalShadeCell(Mixed,X,Y,-1,-1)?.33:.90;};
  const W::Budget NewLimit=BR::MixedBroadLimit(Existing,Limit,true);
  assert(NewLimit.Units<=Limit.Units-48&&NewLimit.Roots<=Limit.Roots-96&&NewLimit.Fallback<=Limit.Fallback-48*63&&NewLimit.Source<=Limit.Source-48*63);
  const auto R0=BR::Append(-1,-1,17,S,0,Mixed,Existing,NewLimit,M,Crowns,Habitat,MixedSun,Clear,Clear,true);
  const auto R1=BR::Append(-1,-1,17,S,0,Repeat,Existing,NewLimit,M,Crowns,Habitat,MixedSun,Clear,Clear,true);
  assert(R0.Valid&&R1.Valid&&R0.Pockets>0&&R0.OpenCellRejected>0&&Mixed.Seats.size()>0&&Mixed.Seats.size()==Repeat.Seats.size());
  assert(Existing.Units+Mixed.Cost.Units<=NewLimit.Units&&Existing.Roots+Mixed.Cost.Roots<=NewLimit.Roots&&Mixed.OpenAreaEligibleCells==OpenCells);
  for(std::size_t I=0;I<Mixed.Seats.size();++I){const auto& V=Mixed.Seats[I];assert(BR::LocalShadeCell(Mixed,V.Pose.X,V.Pose.Y,-1,-1)&&V.Pose.Id==Repeat.Seats[I].Pose.Id&&V.Pose.X==Repeat.Seats[I].Pose.X&&V.Pose.Z==Repeat.Seats[I].Pose.Z);
   const auto B=W::Frame(Habitat(V.Pose.X,V.Pose.Y),V.Pose.Yaw);for(const auto& Root:S[V.SourceIndex].Data.Roots){const auto D=W::Offset(B,Root);assert(BR::LocalShadeCell(Mixed,V.Pose.X+D.X,V.Pose.Y+D.Y,-1,-1));}}
  std::printf("PN_PATCH_ECOTONE_SYNTHETIC open=%u pockets=%u broad=%zu roots=%u reserved_blade_units=%u native=0 optical=0\n",OpenCells,R0.Pockets,Mixed.Seats.size(),Mixed.Cost.Roots,Limit.Units-NewLimit.Units);
 }
 const W::Budget Exhausted=BR::MixedBroadLimit(Existing,{1240,4080,205000,205000},true);assert(Exhausted.Units==Existing.Units&&Exhausted.Roots==Existing.Roots);
 std::printf("PN_BROAD_ROSETTE_SYNTHETIC seats=%zu roots=%u tris=%u source_alpha_sum=%.6f no_native=1\n",P.Seats.size(),P.Cost.Roots,P.Cost.Source,P.SourceProjection);}
