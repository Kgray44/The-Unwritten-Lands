#pragma once
#include "HanamiWildGrassPlan.h"
#include <optional>
// Future independently authored LOD0 blade subsets only. Does not activate
// vendor assets or claim current original LOD/root or wind qualification.
namespace WildwoodStudio::PNMeadowConnectedBlade {
namespace W=HanamiWildGrass;namespace G=W::G;namespace A=W::A;namespace O=W::O;
struct Source {
 std::uint64_t Id=0;
 unsigned Triangles=0,Cell=0;
 G::Root OriginalPivot{},Heel{};
 std::array<G::Root,2> Bottom{},Emergence{};
};
inline bool Valid(const Source& S){
 if(!S.Id||S.Triangles<21||S.Triangles>63||!G::FiniteRoot(S.OriginalPivot)||!G::FiniteRoot(S.Heel))return false;
 for(unsigned I=0;I<2;++I){
  if(!G::FiniteRoot(S.Bottom[I])||!G::FiniteRoot(S.Emergence[I])||std::abs(S.Emergence[I].Z-S.Bottom[I].Z-.055)>1.e-7||
     std::sqrt(std::pow(S.Bottom[I].X-S.Heel.X,2)+std::pow(S.Bottom[I].Y-S.Heel.Y,2)+std::pow(S.Bottom[I].Z-S.Heel.Z,2))>.004)return false;
 }
 return std::abs((S.Bottom[0].X+S.Bottom[1].X)*.5-S.Heel.X)<1.e-8&&
        std::abs((S.Bottom[0].Y+S.Bottom[1].Y)*.5-S.Heel.Y)<1.e-8&&
        std::abs((S.Bottom[0].Z+S.Bottom[1].Z)*.5-S.Heel.Z)<1.e-8;
}
struct Seat{std::uint64_t Id=0,SourceId=0;G::Root Origin{};W::Basis Basis{};std::array<O::Point,2> ActualRoots{};unsigned Triangles=0;double Yaw=0.;};
// The exact original source vertices remain in original mesh-local frame.
// Move each genuine connected blade rigidly, not its individual triangle
// vertices. The derivative must retain original local coordinates and UV1.
inline G::Root Difference(G::Root L,G::Root R){return {L.X-R.X,L.Y-R.Y,L.Z-R.Z};}
inline bool Reserve(W::Budget& Used,W::Budget Limit,unsigned Tris){
 if(Used.Units>=Limit.Units||Used.Roots>Limit.Roots||Used.Source>Limit.Source||Used.Fallback>Limit.Fallback||
    Limit.Roots-Used.Roots<2||Limit.Source-Used.Source<Tris||Limit.Fallback-Used.Fallback<Tris)return false;
 ++Used.Units;Used.Roots+=2;Used.Source+=Tris;Used.Fallback+=Tris;return true;
}
template<class Sample,class Light,class Clear>
std::optional<Seat> Place(const Source& S,std::uint64_t Id,double X,double Y,double Yaw,
 double Slow,const Sample& Query,const Light& Sun,const Clear& RootClear,O::RootIndex& ExistingRoots,
 W::Budget& Used,W::Budget Limit){
 if(!Valid(S)||!Id||!std::isfinite(X+Y+Yaw+Slow))return {};
 const auto H=Query(X,Y);
 if(W::Density(H,Sun(X,Y,H),Slow)<=0.)return {};
 const auto B=W::Frame(H,Yaw);if(!B.Valid)return {};
 const auto HC=W::Offset(B,S.Heel);
 double Low=-1.e20,High=1.e20;std::vector<O::Point> Roots;Roots.reserve(2);
 for(unsigned I=0;I<2;++I){
  const auto R=Difference(W::Offset(B,S.Bottom[I]),HC),E=Difference(W::Offset(B,S.Emergence[I]),HC);
  const double RX=X+R.X,RY=Y+R.Y,EX=X+E.X,EY=Y+E.Y;
  const auto Q=Query(RX,RY),U=Query(EX,EY);
  if(W::Density(Q,Sun(RX,RY,Q),Slow)<=0.||!RootClear(RX,RY,.004)||!U.Valid||U.Wet||U.Channel||U.WaterDepthM>.001)return {};
  Low=std::max({Low,Q.HeightM-R.Z-W::MaxBurial,U.HeightM-E.Z+W::MinEmergence});
  High=std::min(High,Q.HeightM-R.Z-W::MinBurial);
  if(Low>High)return {};
  Roots.push_back({RX,RY});
 }
 if(!std::isfinite(Low+High)||Low>High||!ExistingRoots.Clears(Roots))return {};
 W::Budget Next=Used;if(!Reserve(Next,Limit,S.Triangles))return {};
 ExistingRoots.Add(Roots);Used=Next;
 // Origin is actual mesh transform translation, not the measured heel.
 return Seat{Id,S.Id,{X-HC.X,Y-HC.Y,(Low+High)*.5-HC.Z},B,{Roots[0],Roots[1]},S.Triangles,Yaw};
}
}
