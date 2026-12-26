#pragma once
// Same bounded source route and obstacle predicate, independent of UE state.
#include "ForestArt.h"
#include "StudioMixedForestWalk.h"
#include <map>
namespace WildwoodStudio::MixedRoutePhysical {
namespace A=ForestArt;
namespace MW=MixedWalk; // exact namespace in StudioMixedForestWalk.h
struct Result{
 std::vector<MW::Route> Routes;
 MW::Diagnostics Coarse,Fine;
 unsigned DryReject=0,HeightReject=0,SideReject=0,ObstacleReject=0,CanopyTiles=0,NearTiles=0;
 bool Canceled=false;unsigned BudgetTruncatedTiles=0;
};
template<class Sample,class TilePlan,class Cancel>
Result Build(const Sample& sample,const TilePlan& tile,const Cancel& cancel,A::Role requiredTree){
 Result out;
 const auto Habitat=[&](MW::Point p){const auto h=sample(p.X,p.Y);return MW::Habitat{A::Safe(h,.32,1.2)&&!h.Wet&&h.WaterDepthM<=.001&&h.RockPotential<.70,h.HeightM,h.CanopyPotential,h.Exposure};};
 using Key=std::pair<int,int>;
 const auto tileAt=[](MW::Point p){return Key{int(std::floor(p.X/16.)),int(std::floor(p.Y/16.))};};
 std::map<Key,std::vector<A::Placement>> canopy,near;
 const std::vector<A::Placement> empty;
 const auto At=[&](Key k,bool far)->const std::vector<A::Placement>&{
  if(cancel())return empty;
  auto& layer=far?canopy:near;if(const auto it=layer.find(k);it!=layer.end())return it->second;
  auto plan=tile(k.first,k.second,far);
  // Exact original accepted tile budget, including any canonical truncation.
  out.BudgetTruncatedTiles+=unsigned(plan.Truncated!=0);
  std::erase_if(plan.Items,[](const A::Placement& p){return p.Interaction!=A::Contact::Trunk&&p.Interaction!=A::Contact::Obstacle;});
  return layer.emplace(k,std::move(plan.Items)).first->second;
 };
 const auto Edge=[&](MW::Point a,MW::Point b){
  const double distance=MW::Distance(a,b);if(distance<=0.)return false;
  const double dx=(b.X-a.X)/distance,dy=(b.Y-a.Y)/distance;
  const int samples=int(std::ceil(distance));double previous=Habitat(a).Height;
  for(int i=0;i<=samples;++i){
   if(cancel())return false;
   const MW::Point p{a.X+dx*distance*i/samples,a.Y+dy*distance*i/samples};const auto h=Habitat(p);
   if(!h.Dry){++out.DryReject;return false;}if(std::abs(h.Height-previous)>.35){++out.HeightReject;return false;}previous=h.Height;
   for(double side:{-.65,.65})if(!Habitat({p.X-dy*side,p.Y+dx*side}).Dry){++out.SideReject;return false;}
   A::Placement probe;probe.X=p.X;probe.Y=p.Y;probe.HeelRadiusM=.75;probe.Kind=A::Role::Grass;probe.Interaction=A::Contact::Obstacle;
   const auto cell=tileAt(p);
   for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)for(bool far:{true,false})for(const auto& art:At({cell.first+x,cell.second+y},far))
    if((art.Interaction==A::Contact::Trunk||art.Interaction==A::Contact::Obstacle)&&A::PhysicalConflict(probe,art)){++out.ObstacleReject;return false;}
  }
  return true;
 };
 const auto OakNear=[&](MW::Point p){
  const auto cell=tileAt(p);
  for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)for(const auto& art:At({cell.first+x,cell.second+y},true))
   if(art.Kind==requiredTree){const double dx=p.X-art.X,dy=p.Y-art.Y;if(dx*dx+dy*dy<=225.)return true;}
  return false;
 };
 const auto stop=[&](){return cancel();};
 out.Routes=MW::Plan(Habitat,Edge,OakNear,&out.Coarse,&out.Fine,stop);
 out.Canceled=cancel();out.CanopyTiles=unsigned(canopy.size());out.NearTiles=unsigned(near.size());
 if(out.Canceled)out.Routes.clear();
 return out;
}
}
