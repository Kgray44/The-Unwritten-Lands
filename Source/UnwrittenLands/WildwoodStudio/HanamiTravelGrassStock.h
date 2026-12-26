#pragma once
#include "HanamiHorizonEcology.h"
#include <tuple>
namespace WildwoodStudio::HanamiTravelGrassStock {
namespace H=HanamiHorizonEcology;namespace B=HanamiBroadField;namespace A=ForestArt;
inline constexpr unsigned BroadTiles=9,HorizonTiles=H::MaxChunks;
enum class Role:unsigned{Broad,Horizon};
struct Key{int X=0,Y=0;Role Layer=Role::Broad;bool operator<(const Key& R)const{return std::tie(X,Y,Layer)<std::tie(R.X,R.Y,R.Layer);}bool operator==(const Key& R)const{return X==R.X&&Y==R.Y&&Layer==R.Layer;}};
struct Cost{unsigned Roots=0,NearTriangles=0,TallTriangles=0,Patches=0;bool operator==(const Cost& R)const{return Roots==R.Roots&&NearTriangles==R.NearTriangles&&TallTriangles==R.TallTriangles&&Patches==R.Patches;}};
struct ReadyPlan{
 Key Tile;std::uint64_t CanonicalGeneration=0,PlanDigest=0;
 Cost Stock;double HabitatScore=0.;
 bool CompleteCanonical=false,CompleteCrownHalo=false,PhysicalSample=false,SupplementOnly=false;
};
inline bool Good(const ReadyPlan& P){
 if(!P.CanonicalGeneration||!P.PlanDigest||!P.CompleteCanonical||!P.CompleteCrownHalo||!P.PhysicalSample||!P.SupplementOnly||!std::isfinite(P.HabitatScore)||P.HabitatScore<=0.||!P.Stock.Roots)return false;
 const auto& C=P.Stock;
 if(P.Tile.Layer==Role::Broad)return C.Roots<=B::RootCap&&C.NearTriangles<=B::NearTriangleCap&&C.TallTriangles<=B::TallTriangleCap&&C.Patches&&C.Patches<=B::PatchCap&&C.Roots>=C.Patches*B::PerPatchMinimum;
 return C.Roots<=H::MaxRootsPerChunk&&C.NearTriangles==0&&C.Patches==0&&C.TallTriangles<=C.Roots*H::SourceTriangleCeiling&&C.TallTriangles>0;
}
struct Ledger{unsigned BroadCount=0,HorizonCount=0,Roots=0,NearTriangles=0,TallTriangles=0;};
inline bool Spend(Ledger& L,const ReadyPlan& P){
 if(!Good(P))return false;
 const bool Broad=P.Tile.Layer==Role::Broad;const auto& C=P.Stock;
 if((Broad&&L.BroadCount>=BroadTiles)||(!Broad&&L.HorizonCount>=HorizonTiles)||
    L.Roots>H::ExistingRootBudget||L.TallTriangles>H::ExistingTallBudget||L.NearTriangles>BroadTiles*B::NearTriangleCap||
    C.Roots>H::ExistingRootBudget-L.Roots||C.TallTriangles>H::ExistingTallBudget-L.TallTriangles||C.NearTriangles>BroadTiles*B::NearTriangleCap-L.NearTriangles)return false;
 ++(Broad?L.BroadCount:L.HorizonCount);L.Roots+=C.Roots;L.NearTriangles+=C.NearTriangles;L.TallTriangles+=C.TallTriangles;return true;
}
inline double Dist(const Key& K,double X,double Y){return std::hypot((K.X+.5)*A::TileM-X,(K.Y+.5)*A::TileM-Y);}
inline bool Range(const Key& K,double X,double Y,bool Resident){
 if(!std::isfinite(X+Y))return false;
 if(K.Layer==Role::Broad)return B::PilotTile(K.X,K.Y,X,Y);
 const double D=Dist(K,X,Y);
 // Entire signed selection independent of camera yaw and current frame;
 // resident hysteresis avoids repeated rebuilds around the 44m boundary.
 return D>=44.-(Resident?4.:0.)&&D<=H::CullEndM+(Resident?4.:0.);
}
inline bool Same(const ReadyPlan& L,const ReadyPlan& R){return L.Tile==R.Tile&&L.CanonicalGeneration==R.CanonicalGeneration&&L.PlanDigest==R.PlanDigest&&L.Stock==R.Stock;}
using Roster=std::map<Key,ReadyPlan>;
struct Selection{bool Valid=false;Roster Desired;};
inline Selection Select(const std::vector<ReadyPlan>& Rows,double X,double Y,const Roster& Resident){
 if(!std::isfinite(X+Y))return {};
 struct Rank{ReadyPlan P;double Score;unsigned Bucket;};
 std::vector<Rank> Near,Far;std::set<Key> Seen;
 for(const auto& P:Rows){
  if(!Seen.insert(P.Tile).second)return {}; // ambiguous generation HOLD
  const auto It=Resident.find(P.Tile);const bool Prior=It!=Resident.end()&&Same(It->second,P);
  if(!Good(P)||!Range(P.Tile,X,Y,Prior))continue;
  const double DX=(P.Tile.X+.5)*A::TileM-X,DY=(P.Tile.Y+.5)*A::TileM-Y,D=std::hypot(DX,DY);
  const unsigned Sect=unsigned(std::min(7.,std::floor((std::atan2(DY,DX)+A::Pi)/(2.*A::Pi)*8.)));
  const unsigned Band=D<80.?0u:1u;
  const double RankScore=P.HabitatScore*(Prior?1.12:1.);
  (P.Tile.Layer==Role::Broad?Near:Far).push_back({P,RankScore,8*Band+Sect});
 }
 const auto Sort=[](const Rank& L,const Rank& R){return L.Score!=R.Score?L.Score>R.Score:L.P.Tile<R.P.Tile;};
 std::sort(Near.begin(),Near.end(),Sort);std::sort(Far.begin(),Far.end(),Sort);
 Roster Out;Ledger Used;std::set<std::pair<int,int>> PhysicalTiles;
 const auto Try=[&](const Rank& R){const auto XY=std::pair<int,int>{R.P.Tile.X,R.P.Tile.Y};if(PhysicalTiles.count(XY)||!Spend(Used,R.P))return false;PhysicalTiles.insert(XY);Out.emplace(R.P.Tile,R.P);return true;};
 for(const auto& P:Near)Try(P);
 // Remaining stock goes to coherent actual rooted patches, distributed
 // over octants and distance instead of concentrating in a single valley.
 // No duplicate broad/horizon layer in the same tile.
 std::array<unsigned,16> Buckets{};
 for(unsigned Pass=1;Pass<=HorizonTiles&&Used.HorizonCount<HorizonTiles;++Pass)for(const auto& P:Far){
  if(Used.HorizonCount>=HorizonTiles)break;
  if(Buckets[P.Bucket]<Pass&&Try(P))++Buckets[P.Bucket];
 }
 return {true,std::move(Out)};
}
enum class Operation:unsigned{None,Retire,Build};
struct Action{Operation Kind=Operation::None;ReadyPlan Plan;};
// The existing world owner owns this one lease book and actual component
// registrations. Pending source plans count against stock until their
// real component registration or destruction is acknowledged. A ready
// plan can be stale even at the same signed coordinate after replacement.
class LeaseBook{
 Roster Live;Action Pending;
public:
 const Roster& Resident()const{return Live;}
 const Action& InFlight()const{return Pending;}
 Action Next(const Selection& SelectionNow){
  if(!SelectionNow.Valid||Pending.Kind!=Operation::None)return {};
  const auto& Wanted=SelectionNow.Desired;
  for(const auto& R:Live){const auto It=Wanted.find(R.first);if(It==Wanted.end()||!Same(R.second,It->second)){Pending={Operation::Retire,R.second};return Pending;}}
  Ledger Used;for(const auto& R:Live)if(!Spend(Used,R.second))return {};
  for(const auto& R:Wanted)if(!Live.count(R.first)){
   bool Duplicate=false;for(const auto& P:Live)if(P.first.X==R.first.X&&P.first.Y==R.first.Y)Duplicate=true;
   if(!Duplicate&&Spend(Used,R.second)){Pending={Operation::Build,R.second};return Pending;}
  }
  return {};
 }
 bool CompleteRetirement(const ReadyPlan& P,bool ActualComponentRetired){
  if(Pending.Kind!=Operation::Retire||!Same(Pending.Plan,P)||!ActualComponentRetired)return false;
  if(Live.erase(P.Tile)!=1)return false;
  Pending={};return true;
 }
 bool CompleteBuild(const ReadyPlan& Actual,const Selection& Current,bool ActualComponentRegistered){
  if(!Current.Valid||Pending.Kind!=Operation::Build||!ActualComponentRegistered||!Same(Pending.Plan,Actual))return false;
  const auto Desired=Current.Desired.find(Actual.Tile);if(Desired==Current.Desired.end()||!Same(Desired->second,Actual))return false;
  // stale or failed registration must be destroyed by the actual owner,
  // not silently committed nor released while a component remains alive.
  if(!Live.emplace(Actual.Tile,Actual).second)return false;
  Pending={};return true;
 }
 bool CompleteOwnerTrim(const ReadyPlan& P,bool ActualComponentRetired){
  if(!ActualComponentRetired||Pending.Kind!=Operation::None)return false;
  const auto It=Live.find(P.Tile);if(It==Live.end()||!Same(It->second,P))return false;Live.erase(It);return true;
 }
 bool AbandonBuild(const ReadyPlan& P,bool ActualNoComponentRemains){if(Pending.Kind!=Operation::Build||!Same(Pending.Plan,P)||!ActualNoComponentRemains)return false;Pending={};return true;}
};
}
