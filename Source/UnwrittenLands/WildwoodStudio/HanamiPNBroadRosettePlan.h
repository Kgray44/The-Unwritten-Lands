#pragma once
#include "HanamiWildGrassPlan.h"
namespace WildwoodStudio::HanamiPNBroadRosette {
namespace W=HanamiWildGrass;namespace A=ForestArt;namespace G=Ecology::AuthoredGrassFamily;
// Two actual low broad-leaf source forms; the separately sampled blue-violet
// flower remains a later edge guild, not a substitute for leafy green cover.
// Private source geometry and exact package/optical admission are separate.
inline constexpr unsigned MaxUnits=88,MaxRootPairs=1056,MaxTriangles=25080;
inline constexpr double MinCenterM=.31,EdgeM=.20,MinBurialM=.003,MaxBurialM=.012,MinEmergenceM=.006;
inline constexpr std::array<unsigned,2> Tris={285,258},Endpoints={12,10};
inline constexpr std::array<double,2> AlphaProjection={.082344,.054700};
inline constexpr std::array<std::array<double,3>,2> Dims={{{.4201105499,.5174054718,.1103398132},{.4618102264,.3644588470,.1215000248}}};
inline bool Valid(const W::Source& S,unsigned Variant){
 if(Variant>=Tris.size()||!G::TrialEligible(S.Data)||S.Data.Kind!=G::Family::ProjectNaturePivot||S.Data.Use!=G::Role::Shade||S.Data.Mode!=G::Wind::PivotHierarchy||S.Data.NativeNanite||S.Data.NativeTriangles!=Tris[Variant]||S.Fallback!=Tris[Variant]||S.Data.Roots.size()!=Endpoints[Variant]||S.Emergence.size()!=S.Data.Roots.size()||std::abs(S.Data.ProjectedUnionM2-AlphaProjection[Variant])>1.e-9)return false;
 if(std::abs(S.Data.NativeWidthM-Dims[Variant][0])>.001||std::abs(S.Data.NativeDepthM-Dims[Variant][1])>.001||std::abs(S.Data.NativeHeightM-Dims[Variant][2])>.001||S.Data.NativeRadiusM<.26||S.Data.NativeRadiusM>.36)return false;
 for(std::size_t I=0;I<S.Data.Roots.size();++I){const auto& R=S.Data.Roots[I];const auto& E=S.Emergence[I];if(!G::FiniteRoot(E)||R.Z<-.006||R.Z>.006||std::hypot(R.X,R.Y)>.06||std::hypot(E.X,E.Y)>.10||E.Z-R.Z<.012||E.Z-R.Z>.10)return false;}
 return true;
}
inline bool Habitat(const A::Site& H,double Light){
 // Real mapped spring shade and moisture, not open meadow stock, wet shore,
 // exposed rock or an invented botanical tolerance claim.
 return H.Valid&&H.Biome.Active&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.NormalZ>=.94&&H.Slope<=.32&&H.DrainageDistanceM>=1.8&&H.Moisture>=.32&&H.Moisture<=.92&&H.RockPotential<.48&&H.Exposure<=.58&&H.Biome.HanamiFloor>.35&&std::isfinite(Light)&&Light>=.12&&Light<=.62;
}
struct Result{bool Valid=true;unsigned Pockets=0,Considered=0,HabitatRejected=0,SupportRejected=0,ClearanceRejected=0,SpacingRejected=0,OpenCellRejected=0,BudgetRejected=0;};
// Reserve the original near 48 connected blades first (2 real roots each);
// optional fine and broad share the remaining residual rather than vetoing
// an entire mixed tile. Costs are conservative actual PN triangle maxima.
inline W::Budget MixedBroadLimit(W::Budget Used,W::Budget Cap,bool Fine){
 const auto R=[](unsigned Limit,unsigned U){return Limit>U?Limit-U:0u;};
 const unsigned Available=std::min({R(Cap.Units,Used.Units),R(Cap.Roots,Used.Roots)/2,R(Cap.Fallback,Used.Fallback)/63,R(Cap.Source,Used.Source)/63});
 const unsigned Keep=Available<=48?Available:48+(Fine?std::min(152u,(Available-48)/2):0u);
 return {Cap.Units-Keep,Cap.Roots-Keep*2,Cap.Fallback-Keep*63,Cap.Source-Keep*63};
}
inline bool LocalShadeCell(const W::Plan& Plan,double X,double Y,int TX,int TY){
 const int C=static_cast<int>(std::floor(X-TX*A::TileM)),R=static_cast<int>(std::floor(Y-TY*A::TileM));
 return C>=0&&C<16&&R>=0&&R<16&&Plan.OpenAreaCellGoals[unsigned(R*16+C)]<=0.;
}
// Actual source alpha sum is not native raster coverage. Old tall/PN seats are
// preserved exactly and debit the same global cap before a new leaf is chosen.
template<class Sample,class Light,class Foot,class Heel>
Result Append(int TX,int TY,std::uint64_t Seed,const std::vector<W::Source>& All,unsigned Start,W::Plan& Plan,W::Budget Existing,W::Budget SharedLimit,const A::CrownMetrics& Metrics,const std::vector<A::Placement>& Crowns,const Sample& Query,const Light& Sun,const Foot& Clear,const Heel& RootClear,bool PatchEcotone=false){
 Result Out;if(Start>=All.size()||All.size()-Start>2||!Valid(All[Start],0)){Out.Valid=false;return Out;}const bool Two=All.size()-Start==2;if(Two&&(!Valid(All[Start+1],1)||All[Start].Data.Id==All[Start+1].Data.Id)){Out.Valid=false;return Out;}
 W::Budget Added{},Total{Existing.Units+Plan.Cost.Units,Existing.Roots+Plan.Cost.Roots,Existing.Fallback+Plan.Cost.Fallback,Existing.Source+Plan.Cost.Source};
 const double x0=TX*A::TileM,y0=TY*A::TileM;struct Pocket{std::uint64_t Id;double X,Y,Weight;};std::vector<Pocket> Pockets;
 const auto Parent=[&](double X,double Y){for(const auto& C:Crowns){if(!A::Mature(C.Kind))continue;const auto* D=Metrics.Scan(C.Kind,C.Variant);if(!D)continue;const double Distance=std::hypot(X-C.X,Y-C.Y);if(Distance>=1.0&&Distance<=.5*std::max(D->WidthM,D->DepthM)*C.Scale)return true;}return false;};
 for(int Y=0;Y<8;++Y)for(int X=0;X<8;++X){const auto K=A::Key(TX*8+X,TY*8+Y,Seed,0x504e524f53455454ull);const double PX=x0+2.*X+1.+.7*(A::Unit(K^1)-.5),PY=y0+2.*Y+1.+.7*(A::Unit(K^2)-.5);if(PatchEcotone&&!LocalShadeCell(Plan,PX,PY,TX,TY)){++Out.OpenCellRejected;continue;}const auto H=Query(PX,PY);const double L=Sun(PX,PY,H);if(!Habitat(H,L)||!Parent(PX,PY)){++Out.HabitatRejected;continue;}const double Soil=A::Region(PX,PY,5.5,Seed,0x504e5348414445ull);if(Soil<.32)continue;Pockets.push_back({K,PX,PY,Soil+.20*(1.-L)+.12*H.Moisture});}
 std::sort(Pockets.begin(),Pockets.end(),[](const auto& L,const auto& R){return L.Weight!=R.Weight?L.Weight>R.Weight:L.Id<R.Id;});
 // Bounded six colonies, irregular golden-angle child proposals from signed
 // deterministic cells, not one checkerboard scatter over the entire tile.
 if(Pockets.size()>6)Pockets.resize(6);Out.Pockets=unsigned(Pockets.size());
 Ecology::BermudaOrganicBeds::RootIndex Occupied;std::vector<std::array<double,2>> Centers;
 for(const auto& S:Plan.Seats){if(S.SourceIndex>=Start){Out.Valid=false;return Out;}const auto& P=S.Pose;A::Site H;H.NormalX=P.NX;H.NormalY=P.NY;H.NormalZ=P.NZ;const auto B=W::Frame(H,P.Yaw);if(!B.Valid){Out.Valid=false;return Out;}const auto& Src=All[S.SourceIndex];std::vector<Ecology::BermudaOrganicBeds::Point> Points;for(const auto& R:Src.Data.Roots){const auto O=W::Offset(B,R);Points.push_back({P.X+O.X,P.Y+O.Y});}Occupied.Add(Points);}
 // Interleave proposals across actual ecological pockets; same stable prefix
 // irrespective of near arrival order. Existing grass not replaced/displaced.
 for(unsigned J=0;J<30&&Added.Units<MaxUnits;++J)for(const auto& P:Pockets){if(Added.Units>=MaxUnits)break;++Out.Considered;const auto K=A::Mix(P.Id^A::Mix(0x504e4348494c44ull+J));const double Theta=2.*A::Pi*A::Unit(P.Id^3)+2.399963229728653*J+.12*(A::Unit(K^4)-.5),Rad=.16+1.04*std::sqrt(double(J+1)/30.);const double X=P.X+Rad*std::cos(Theta),Y=P.Y+Rad*std::sin(Theta);
  if(X<x0+EdgeM||X>x0+A::TileM-EdgeM||Y<y0+EdgeM||Y>y0+A::TileM-EdgeM)continue;
  if(PatchEcotone&&!LocalShadeCell(Plan,X,Y,TX,TY)){++Out.OpenCellRejected;continue;}const auto H=Query(X,Y);const double L=Sun(X,Y,H);if(!Habitat(H,L)||!Parent(X,Y)){++Out.HabitatRejected;continue;}
  if(std::any_of(Centers.begin(),Centers.end(),[&](const auto& C){return std::hypot(X-C[0],Y-C[1])<MinCenterM;})){++Out.SpacingRejected;continue;}
  const unsigned Variant=!Two||A::Unit(K^5)<.63?0u:1u;const auto& S=All[Start+Variant];auto Next=Total,Local=Added;
  if(!W::Spend(Next,SharedLimit,S)||!W::Spend(Local,{MaxUnits,MaxRootPairs,MaxTriangles,MaxTriangles},S)){++Out.BudgetRejected;continue;}
  if(!Clear(X,Y,S.Data.NativeRadiusM)){++Out.ClearanceRejected;continue;}
  const double Yaw=2.*A::Pi*A::Unit(K^6);const auto Basis=W::Frame(H,Yaw);if(!Basis.Valid){++Out.SupportRejected;continue;}
  double Low=-1.e20,High=1.e20;bool Fits=true;std::vector<Ecology::BermudaOrganicBeds::Point> Roots;
  for(std::size_t I=0;I<S.Data.Roots.size();++I){const auto R=W::Offset(Basis,S.Data.Roots[I]),E=W::Offset(Basis,S.Emergence[I]);const double RX=X+R.X,RY=Y+R.Y,EX=X+E.X,EY=Y+E.Y;const auto Q=Query(RX,RY),U=Query(EX,EY);
   if((PatchEcotone&&(!LocalShadeCell(Plan,RX,RY,TX,TY)||!LocalShadeCell(Plan,EX,EY,TX,TY)))||!RootClear(RX,RY,.004)||!Habitat(Q,Sun(RX,RY,Q))||!U.Valid||U.Wet||U.Channel||U.WaterDepthM>.001){Fits=false;break;}
   Low=std::max({Low,Q.HeightM-R.Z-MaxBurialM,U.HeightM-E.Z+MinEmergenceM});High=std::min(High,Q.HeightM-R.Z-MinBurialM);if(Low>High){Fits=false;break;}Roots.push_back({RX,RY});}
  if(!Fits||!std::isfinite(Low+High)||Low>High){++Out.SupportRejected;continue;}
  // Source contains pairs within the same coherent stem. Inter-source root
  // exclusion uses actual previous stock; no collision against own paired tip.
  if(!Occupied.Clears(Roots)){++Out.SpacingRejected;continue;}
  const auto Id=A::Mix(K^0x504e524f4f54ull);if(!Id||std::any_of(Plan.Seats.begin(),Plan.Seats.end(),[&](const auto& Seat){return Seat.Pose.Id==Id;})){Out.Valid=false;return Out;}
  Occupied.Add(Roots);Centers.push_back({X,Y});Added=Local;Total=Next;
  Plan.Seats.push_back({{Id,S.Data.Id,X,Y,(Low+High)*.5,Yaw,0.,S.Data.ProjectedUnionM2,S.Data.NativeTriangles,unsigned(Roots.size()),Basis.NX,Basis.NY,Basis.NZ},Start+Variant});
  Plan.SourceProjection+=S.Data.ProjectedUnionM2;
 }
 Plan.Cost={Total.Units-Existing.Units,Total.Roots-Existing.Roots,Total.Fallback-Existing.Fallback,Total.Source-Existing.Source};return Out;
}
}
