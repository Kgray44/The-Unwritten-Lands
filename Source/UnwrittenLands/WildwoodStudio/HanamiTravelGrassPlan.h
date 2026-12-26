#pragma once
#include "HanamiTravelGrassStock.h"
namespace WildwoodStudio::HanamiTravelGrassPlan {
namespace A=ForestArt;namespace T=HanamiTravelGrassStock;namespace H=HanamiHorizonEcology;
// Input is the immutable, complete canonical near plan and actual qualified
// crown/midstory halo from the existing world planner. Caller supplies a
// private gate and only requests these plans from its bounded worker.
template<class Sampler,class Clear>
A::TilePlan Build(T::Role Role,const A::TilePlan& Canonical,std::uint64_t Seed,const Sampler& Sample,const Clear& ClearRoot,
                  const A::CrownMetrics& Metrics,const std::vector<A::Placement>& Crown,const std::vector<A::Placement>& Midstory,
                  H::Budget HorizonBudget,bool CompleteSource,bool ExplicitTravelScope){
 A::TilePlan Out;Out.X=Canonical.X;Out.Y=Canonical.Y;
 if(!CompleteSource||!ExplicitTravelScope||Canonical.Truncated||Canonical.HanamiFieldRoots||Canonical.HorizonRoots)return Out;
 if(Role==T::Role::Broad){
  // Same native source generator, same signed bed/root identities. Anchor
  // only authorizes this requested tile, not an alternate seed or pose.
  auto Local=Metrics;Local.HanamiBroadField=true;
  Local.HanamiBroadFieldX=(Canonical.X+.5)*A::TileM;Local.HanamiBroadFieldY=(Canonical.Y+.5)*A::TileM;
  auto Full=Canonical;
  A::AppendHanamiBroadField(Full,Seed,Sample,ClearRoot,Local,Crown,Midstory);
  if(Full.Items.size()<Canonical.Items.size()||!std::equal(Canonical.Items.begin(),Canonical.Items.end(),Full.Items.begin())||
     Full.Items.size()-Canonical.Items.size()!=Full.HanamiFieldRoots){++Out.Truncated;return Out;}
  Out.HanamiFieldRoots=Full.HanamiFieldRoots;Out.HanamiFieldPatches=Full.HanamiFieldPatches;
  Out.HanamiFieldNearTriangles=Full.HanamiFieldNearTriangles;Out.HanamiFieldTallTriangles=Full.HanamiFieldTallTriangles;
  Out.HanamiFieldEligibleM2=Full.HanamiFieldEligibleM2;Out.HanamiFieldSourceProjectionM2=Full.HanamiFieldSourceProjectionM2;
  Out.Items.assign(Full.Items.begin()+Canonical.Items.size(),Full.Items.end());
 }else{
  const auto Rank=H::Rank(Seed,Canonical.X,Canonical.Y,Sample,Metrics,Crown,Midstory);
  const auto Extra=H::Build(Rank,Seed,HorizonBudget,Sample,ClearRoot,Metrics,Canonical,Crown,Midstory,false,true);
  for(const auto& R:Extra.Roots){if(!R.Supplemental){++Out.Truncated;return Out;}auto P=R.Place;P.HorizonRoot=true;Out.Items.push_back(P);}
  Out.HorizonRoots=Extra.RootCost;Out.HorizonTriangles=Extra.TriangleCost;
 }
 std::sort(Out.Items.begin(),Out.Items.end(),[](const auto& L,const auto& R){return L.Id<R.Id;});
 return Out;
}
}
