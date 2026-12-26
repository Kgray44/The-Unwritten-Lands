#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

// A future bounded extension of the same canonical canopy owner. No actor,
// generated tree, alternate source asset or camera-dependent tree selection.
namespace WildwoodStudio::HanamiOuterCanopyStock {
struct Key{int X=0,Y=0;auto operator<=>(const Key&)const=default;};
inline constexpr int Bound=16,PrimaryRadius=14,OuterRadius=22;
inline constexpr unsigned MaxOuterTiles=48,MaxOuterInstances=220,MaxOuterMature=144;
inline constexpr double OuterStartCullM=270.,OuterEndCullM=350.;
inline bool Valid(Key K){return K.X>=-Bound&&K.X<Bound&&K.Y>=-Bound&&K.Y<Bound;}
inline int Radius(Key K,Key Focus){return std::max(std::abs(K.X-Focus.X),std::abs(K.Y-Focus.Y));}
inline bool Primary(Key K,Key Focus){return Valid(K)&&Radius(K,Focus)<=PrimaryRadius;}
inline bool Outer(Key K,Key Focus){return Valid(K)&&Radius(K,Focus)>PrimaryRadius&&Radius(K,Focus)<=OuterRadius&&16.*std::hypot(double(K.X-Focus.X),double(K.Y-Focus.Y))<=OuterEndCullM-16.;}
struct Cost{unsigned Tiles=0,Instances=0,Mature=0;std::uint64_t FallbackTriangles=0,SourceTriangles=0;};
inline bool Fits(Cost C,Cost Used,Cost Limit){
 return Used.Tiles<=Limit.Tiles&&Used.Instances<=Limit.Instances&&Used.Mature<=Limit.Mature&&Used.FallbackTriangles<=Limit.FallbackTriangles&&Used.SourceTriangles<=Limit.SourceTriangles&&
 C.Tiles<=Limit.Tiles-Used.Tiles&&C.Instances<=Limit.Instances-Used.Instances&&C.Mature<=Limit.Mature-Used.Mature&&C.FallbackTriangles<=Limit.FallbackTriangles-Used.FallbackTriangles&&C.SourceTriangles<=Limit.SourceTriangles-Used.SourceTriangles;
}
inline Cost Add(Cost A,Cost B){return {A.Tiles+B.Tiles,A.Instances+B.Instances,A.Mature+B.Mature,A.FallbackTriangles+B.FallbackTriangles,A.SourceTriangles+B.SourceTriangles};}
struct Candidate{
 Key Tile{};std::uint64_t CanonicalDigest=0;Cost Stock{};
 double MappedWoodland=0.;bool CompletePlan=false,ExactNativeSources=false,MeasuredFallback=false;
};
struct Selection{bool Valid=false;Cost Used{};std::vector<Key> Keys;};
inline unsigned Sector(Key K,Key F){
 const int X=K.X-F.X,Y=K.Y-F.Y;const unsigned Q=unsigned(X<0)*2u+unsigned(Y<0);
 return Q*2u+unsigned(std::abs(X)<std::abs(Y));
}
inline Selection Choose(Key Focus,const std::vector<Candidate>& Rows,Cost Remaining,const std::set<Key>& Existing){
 Selection O;if(!Valid(Focus)||(!Remaining.FallbackTriangles||!Remaining.SourceTriangles))return O;
 Remaining.Tiles=std::min(Remaining.Tiles,MaxOuterTiles);Remaining.Instances=std::min(Remaining.Instances,MaxOuterInstances);Remaining.Mature=std::min(Remaining.Mature,MaxOuterMature);
 std::set<Key> Seen;std::array<std::vector<Candidate>,8> B;
 for(const auto& C:Rows){
  if(!Valid(C.Tile)||!Seen.insert(C.Tile).second)return {};
  if(!Outer(C.Tile,Focus))continue;
  if(!std::isfinite(C.MappedWoodland)||C.MappedWoodland<0.||C.MappedWoodland>1.)return {};
  // No empty/unverified native source roster, no arbitrary light/soil
  // override: existing mapped woodland selects genuine mature stock only.
  if(!C.CompletePlan||!C.ExactNativeSources||!C.MeasuredFallback||!C.CanonicalDigest||C.MappedWoodland<=.05||C.Stock.Tiles!=1||!C.Stock.Mature||C.Stock.Instances<C.Stock.Mature||(!C.Stock.FallbackTriangles||!C.Stock.SourceTriangles))continue;
  B[Sector(C.Tile,Focus)].push_back(C);
 }
 const auto Rank=[&](const Candidate& C){return double(Radius(C.Tile,Focus))-.80*C.MappedWoodland-(Existing.contains(C.Tile)?.60:0.);};
 for(auto& V:B)std::sort(V.begin(),V.end(),[&](const Candidate& A,const Candidate& C){const double X=Rank(A),Y=Rank(C);return X!=Y?X<Y:A.Tile<C.Tile;});
 std::array<std::size_t,8> At{};bool More=true;
 while(More){More=false;for(unsigned Q=0;Q<8;++Q)while(At[Q]<B[Q].size()){More=true;const auto& C=B[Q][At[Q]++];if(!Fits(C.Stock,O.Used,Remaining))continue;O.Used=Add(O.Used,C.Stock);O.Keys.push_back(C.Tile);break;}}
 O.Valid=true;return O;
}
// A moving primary ring can have a smaller measured five-percent budget.
// Select a deterministic farthest existing OUTER tile only. The caller must
// actually retire its canonical native instance before debiting this stock.
inline bool ReconcileVictim(Key Focus,const std::vector<Candidate>& Live,Cost Used,Cost Limit,Key& Victim){
 if(Fits({},Used,Limit))return false;
 bool Found=false;double Distance=-1.;
 for(const auto& C:Live){
  if(!Valid(C.Tile)||Primary(C.Tile,Focus)||C.Stock.Tiles!=1||!C.CanonicalDigest)continue;
  const double D=std::hypot(double(C.Tile.X-Focus.X),double(C.Tile.Y-Focus.Y));
  if(!Found||D>Distance||(D==Distance&&C.Tile<Victim)){Found=true;Distance=D;Victim=C.Tile;}
 }
 return Found;
}
inline Cost Subtract(Cost A,Cost B){
 if(!Fits(B,{},A))return A;
 return {A.Tiles-B.Tiles,A.Instances-B.Instances,A.Mature-B.Mature,A.FallbackTriangles-B.FallbackTriangles,A.SourceTriangles-B.SourceTriangles};
}
// The runtime must keep BOTH domains in its existing single tile map.
// Transitioning outer->primary is retaining the same generation and digest,
// not creating another instance/representation. Stale outer may retire only
// outside primary and once no canonical tile handoff remains outstanding.
enum class Change:unsigned{Reject,RetainPrimary,RetainOuter,BuildOuter,Retire};
inline Change Transition(Key Tile,Key Focus,bool Existing,std::uint64_t ExistingDigest,std::uint64_t PlannedDigest,const std::set<Key>& Desired){
 if(!Valid(Tile)||!Valid(Focus))return Change::Reject;
 if(Existing&&(!ExistingDigest||(PlannedDigest&&ExistingDigest!=PlannedDigest)))return Change::Reject;
 if(Primary(Tile,Focus))return Existing?Change::RetainPrimary:Change::Reject; // primary owner handles creation
 if(Desired.contains(Tile)&&Outer(Tile,Focus))return Existing?Change::RetainOuter:PlannedDigest?Change::BuildOuter:Change::Reject;
 return Existing?Change::Retire:Change::Reject;
}
}
