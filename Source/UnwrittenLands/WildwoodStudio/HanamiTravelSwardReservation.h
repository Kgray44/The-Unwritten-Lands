#pragma once
#include "BermudaSharedSeatAtlas.h"
#include "HanamiTravelGrassStock.h"
namespace WildwoodStudio::HanamiTravelSwardReservation {
namespace G=Ecology::BermudaSharedSeatAtlas;namespace T=HanamiTravelGrassStock;namespace A=ForestArt;namespace B=HanamiBroadField;
// A shared reservation is source-only until actual atlas owner publishes its
// real registered GPU generation and actual retired-resource fence status.
// It cannot invalidate a living cell just to fit another candidate.
struct AtlasReadback{
 std::uint64_t Revision=0;
 bool RegisteredGroupsExact=false,CommittedGPUExact=false,NoPendingCell=false,RetiredFenceComplete=false;
};
inline bool Stable(const AtlasReadback& R){return R.Revision&&R.RegisteredGroupsExact&&R.CommittedGPUExact&&R.NoPendingCell&&R.RetiredFenceComplete;}
struct Grant{T::ReadyPlan Lease;std::uint64_t AtlasRevision=0;bool Valid=false;};
inline Grant Check(const T::ReadyPlan& Lease,const A::TilePlan& Supplement,const A::CrownMetrics& Metrics,const AtlasReadback& Readback,
 const std::array<G::Cell,G::MaxCells>& Cells,const G::TileTriangleMap& ExistingBroadAndReserved){
 if(!Stable(Readback)||!T::Good(Lease)||Lease.Tile.Layer!=T::Role::Broad||Supplement.HanamiFieldRoots!=Lease.Stock.Roots||
    Supplement.HanamiFieldNearTriangles!=Lease.Stock.NearTriangles||Supplement.HanamiFieldTallTriangles!=Lease.Stock.TallTriangles||
    Supplement.Items.size()!=Lease.Stock.Roots)return {};
 auto Used=ExistingBroadAndReserved;const G::TileKey NewKey{Lease.Tile.X,Lease.Tile.Y};
 if(!Used.count(NewKey))return {}; // absent committed native base is not new stock
 unsigned TotalBroad=0,TotalAtlas=0;
 for(const auto& Row:Used){if(Row.second>B::NearTriangleCap||Row.second>G::BroadNearBudget-TotalBroad)return {};TotalBroad+=Row.second;}
 if(Lease.Stock.NearTriangles>B::NearTriangleCap-Used.at(NewKey)||Lease.Stock.NearTriangles>G::BroadNearBudget-TotalBroad)return {};
 Used[NewKey]+=Lease.Stock.NearTriangles;TotalBroad+=Lease.Stock.NearTriangles;
 G::Clearance NewClear(Supplement.Items,Metrics);
 std::set<std::uint64_t> Ids;std::set<unsigned> AtlasRows;
 for(const auto& C:Cells)if(C.Valid){
  if(!C.Place.Id||!C.Generation||C.Place.Variant>=G::Exact.size()||!Ids.insert(C.Place.Id).second||!AtlasRows.insert(C.Row).second||C.Row>=G::MaxCells||
     C.SubmittedTriangles!=G::Exact[C.Place.Variant].Triangles||C.SubmittedSourceRoots!=G::Exact[C.Place.Variant].Roots||C.Accepted.size()<std::size_t(std::ceil(G::MinAcceptedFraction*C.SubmittedSourceRoots)))return {};
  const G::TileKey Tile{C.Place.TileX,C.Place.TileY};const auto Existing=Used.find(Tile);
  if(Existing==Used.end()||C.SubmittedTriangles>B::NearTriangleCap-Existing->second||C.SubmittedTriangles>G::MaxTriangles-TotalAtlas)return {};
  Existing->second+=C.SubmittedTriangles;TotalAtlas+=C.SubmittedTriangles;
  std::set<unsigned> Ordinals;
  for(const auto& R:C.Accepted){
   // Current authoritative blade and heel clearance, BOTH nominal and
   // actual bottom root coordinates. Keep actual existing atlas roots.
   if(R.Ordinal>=C.SubmittedSourceRoots||!Ordinals.insert(R.Ordinal).second||!std::isfinite(R.NominalX+R.NominalY+R.BottomX+R.BottomY)||
      !NewClear.Blade(R.NominalX,R.NominalY,Ecology::BermudaConformingSward::MeasuredMaxBladeRadiusM)||
      !NewClear.Blade(R.BottomX,R.BottomY,Ecology::BermudaConformingSward::MeasuredMaxBladeRadiusM)||
      !NewClear.Root(R.NominalX,R.NominalY,.004)||!NewClear.Root(R.BottomX,R.BottomY,.004))return {};
  }
 }
 if(TotalAtlas>G::Residual(TotalBroad).SourceTriangles)return {};
 unsigned NearCost=0,TallCost=0;std::set<std::uint64_t> Roots;
 for(const auto& P:Supplement.Items){const auto* Source=B::Find(P.Variant);if(!P.Id||!Roots.insert(P.Id).second||P.Kind!=A::Role::Grass||P.Group!=A::Assembly::GrassField||P.Scale!=1.||P.Interaction!=A::Contact::Rooted||!Source)return {};
  (Source->Tall?TallCost:NearCost)+=Source->Triangles;
 }
 if(NearCost!=Lease.Stock.NearTriangles||TallCost!=Lease.Stock.TallTriangles)return {};
 return {Lease,Readback.Revision,true};
}
// Existing AIsland/atlas owner consumes reserve before native registration.
// While staged/committed, new broad roots MUST enter atlas discovery/root
// clearance and exact BaseTriangles residual. No source visibility until
// actual native registration, and no release until actual unregister.
class Ledger{
 Grant Staged;std::map<T::Key,Grant> Committed;
public:
 bool Reserve(const Grant& G0,const AtlasReadback& Current){
  if(Staged.Valid||!G0.Valid||!Stable(Current)||G0.AtlasRevision!=Current.Revision||Committed.count(G0.Lease.Tile))return false;
  Staged=G0;return true;
 }
 bool Commit(const Grant& G0,const AtlasReadback& Current,bool NativeRegistered){
  if(!Staged.Valid||!NativeRegistered||!Stable(Current)||Current.Revision!=Staged.AtlasRevision||!T::Same(G0.Lease,Staged.Lease)||G0.AtlasRevision!=Staged.AtlasRevision)return false;
  if(!Committed.emplace(G0.Lease.Tile,Staged).second)return false;
  Staged={};return true;
 }
 bool Abort(const Grant& G0,bool ActualNoComponent){if(!Staged.Valid||!ActualNoComponent||!T::Same(G0.Lease,Staged.Lease))return false;Staged={};return true;}
 bool Release(const T::ReadyPlan& P,bool ActualUnregistered){const auto It=Committed.find(P.Tile);if(!ActualUnregistered||It==Committed.end()||!T::Same(It->second.Lease,P))return false;Committed.erase(It);return true;}
 const Grant& Pending()const{return Staged;}
 const std::map<T::Key,Grant>& Residents()const{return Committed;}
};
}
