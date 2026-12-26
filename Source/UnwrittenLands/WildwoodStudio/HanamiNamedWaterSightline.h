#pragma once
#include <cmath>
#include <array>
#include <algorithm>
#include <vector>
namespace WildwoodStudio::HanamiNamedWater {
struct Point {double X=0.,Y=0.;};
struct Plan {Point Start,Approach,Water;double WaterM=0.,DistanceM=0.;};
template<class Sample> bool Dry(const Sample& sample,Point p){
 const auto q=sample(p.X,p.Y);
 return q.Valid&&!q.Wet&&!q.Channel&&q.DepthM<=.001&&q.NZ>=.94;
}
template<class Sample> bool Clear(const Sample& sample,Point a,double eye,Point b,double water){
 const double len=std::hypot(b.X-a.X,b.Y-a.Y);if(len<1.||len>120.)return false;
 const unsigned steps=unsigned(std::ceil(len/.25));
 for(unsigned i=1;i<steps;++i){
  const double t=double(i)/steps;const auto q=sample(a.X+(b.X-a.X)*t,a.Y+(b.Y-a.Y)*t);
  if(!q.Valid||q.HeightM>eye+(water-eye)*t-.015)return false;
 }
 return true;
}
// Named target is a real authored wet sample; never replace it with an
// easier neighboring puddle. Only dry approach anchors are searched.
template<class Sample> std::vector<Plan> Survey(const Sample& sample,Point water,double minimumRadius=8.){
 const auto target=sample(water.X,water.Y);
 if(!target.Valid||!target.Wet||target.DepthM<=.025)return {};
 std::vector<Plan> result;
 for(double radius:{8.,12.,16.,20.,24.,32.,40.,48.,56.,64.,72.,80.,88.,96.,112.})for(unsigned bearing=0;bearing<32;++bearing){
  if(radius<minimumRadius)continue;
  const double theta=6.283185307179586*double(bearing)/32.;
  const double dx=std::cos(theta),dy=std::sin(theta);
  Point start{water.X+radius*dx,water.Y+radius*dy},end{start.X-2.*dx,start.Y-2.*dy};
  bool safe=true;
  for(unsigned step=0;step<=8&&safe;++step)for(double side:{-.6,0.,.6}){
   const double t=.25*step;Point p{start.X-t*dx-side*dy,start.Y-t*dy+side*dx};
   if(!Dry(sample,p)){safe=false;break;}
  }
  if(!safe)continue;
  const auto floor=sample(end.X,end.Y);
  if(!Clear(sample,end,floor.HeightM+1.60,water,target.WaterM+.03))continue;
  result.push_back({start,end,water,target.WaterM,radius});
 }
 return result;
}
}
