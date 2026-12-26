#pragma once
#include "StudioRosewaterLayout.h"
#include <array>
#include <cmath>
#include <optional>
namespace WildwoodStudio::MappedHydraulicAnchors {
struct Anchor {Rosewater::Point P,Wet;double Distance=0.,YawDegrees=0.;};
inline constexpr double Pi=3.14159265358979323846;
template<class Query> bool Dry(const Query& q,double normal=.85){return q.Valid&&!q.Wet&&!q.Channel&&q.DepthM<=.001&&q.NZ>=normal;}
template<class Sample,class Allow> std::optional<Anchor> Bank(const Rosewater::Point& nominal,const Sample& sample,const Allow& allow){
 for(double radius:{0.,2.,4.,6.,8.,10.,12.})for(unsigned i=0;i<(radius==0.?1u:16u);++i){
  const double a=2.*Pi*double(i)/16.;const double x=nominal.X+radius*std::cos(a),y=nominal.Y+radius*std::sin(a);
  const auto q=sample(x,y);if(!Dry(q)||!allow(x,y))continue;
  for(double d:{2.,4.,6.,8.,12.})for(unsigned j=0;j<16;++j){
   const double b=2.*Pi*double(j)/16.,wx=x+d*std::cos(b),wy=y+d*std::sin(b);const auto wet=sample(wx,wy);
   if(!wet.Valid||!wet.Wet||wet.DepthM<=.1)continue;
   bool tangent=false;
   for(double side:{-1.,1.}){bool safe=true;for(double e=0.;e<=3.5;e+=.5){const auto g=sample(x-e*side*std::sin(b),y+e*side*std::cos(b));if(!Dry(g)){safe=false;break;}}tangent|=safe;}
   if(tangent)return Anchor{{x,y,q.HeightM},{wx,wy,wet.WaterM},d,b*180./Pi};
  }
 }
 return {};
}
template<class Sample> bool OutletConnected(const Rosewater::Layout& l,const Sample& sample){
 const auto sill=l.Local(l.OutletSill.X,l.OutletSill.Y);if(sill.Y>=0.)return false;
 const unsigned count=unsigned(std::ceil(-sill.Y/.5));double previous=0.;
 for(unsigned i=0;i<=count;++i){
  const double y=sill.Y*double(i)/count;const auto p=l.World(Rosewater::CenterX(l,y),y,0.);
  const auto q=sample(p.X,p.Y);if(!q.Valid||!q.Wet||q.DepthM<=.025||(i&&q.WaterM>previous+.02))return false;
  previous=q.WaterM;
 }
 return true;
}
template<class Sample> std::optional<Anchor> Outlet(const Rosewater::Layout& l,const Sample& sample){
 if(!OutletConnected(l,sample))return {};
 const auto& p=l.OutletSill;const auto wet=sample(p.X,p.Y);
 if(!wet.Valid||!wet.Wet||!wet.Channel||wet.DepthM<.10)return {};
 std::optional<Anchor> best;double score=-1.e9;
 for(double radius:{2.,3.,4.,5.,6.,8.})for(unsigned i=0;i<16;++i){
  const double a=2.*Pi*i/16.,dx=std::cos(a),dy=std::sin(a),x=p.X+radius*dx,y=p.Y+radius*dy;
  const auto q=sample(x,y);if(!Dry(q,.88)||q.HeightM<.25)continue;
  bool tangent=false;
  for(double sign:{-1.,1.}){bool safe=true;for(double d=0.;d<=3.5;d+=.5){if(!Dry(sample(x-d*dy*sign,y+d*dx*sign))){safe=false;break;}}tangent|=safe;}
  if(!tangent)continue;
  bool valid=true;for(unsigned j=0;j<=8;++j){const double t=double(j)/8.;const auto c=sample(x+(p.X-x)*t,y+(p.Y-y)*t);if(!c.Valid||(j==0&&c.Wet)||(j==8&&(!c.Wet||c.DepthM<.10))){valid=false;break;}}
  if(!valid)continue;
  const double rank=q.NZ+.22*q.Fern-.04*radius-.08*q.Moisture;if(rank<=score)continue;
  score=rank;best=Anchor{{x,y,q.HeightM},{p.X,p.Y,wet.WaterM},radius,std::atan2(p.Y-y,p.X-x)*180./Pi};
 }
 return best;
}
template<class Sample> std::optional<Anchor> Shore(const Sample& sample){
 double best=-1.e9;std::optional<Anchor> out;
 for(int y=-248;y<=248;y+=4)for(int x=-248;x<=248;x+=4){
  if(std::max(std::abs(x),std::abs(y))<200)continue;
  const auto q=sample(x,y);if(!Dry(q,.90)||q.HeightM<.25||q.HeightM>6.)continue;
  double wetDist=99.,yaw=0.;Rosewater::Point wetPoint{};
  constexpr std::array<std::array<double,2>,8> dirs{{{{1,0}},{{-1,0}},{{0,1}},{{0,-1}},{{.707,.707}},{{-.707,.707}},{{.707,-.707}},{{-.707,-.707}}}};
  for(double d:{2.,4.,6.,8.})for(auto v:dirs){const double wx=x+v[0]*d,wy=y+v[1]*d;const auto wet=sample(wx,wy);
   if(wet.Valid&&wet.DepthM>.10&&wet.WaterM<.05&&d<wetDist){wetDist=d;yaw=std::atan2(v[1],v[0]);wetPoint={wx,wy,wet.WaterM};}}
  if(wetDist>8.)continue;
  bool tangent=false;for(double offset:{90.,-90.,135.,-135.}){const double a=yaw+offset*Pi/180.,dx=std::cos(a),dy=std::sin(a);bool safe=true;
   for(double d=0.;d<=8.&&safe;d+=.5)for(double side:{-.5,0.,.5})if(!Dry(sample(x+dx*d-dy*side,y+dy*d+dx*side))){safe=false;break;}
   tangent|=safe;}
  if(!tangent)continue;const double rank=q.NZ-.05*wetDist-.02*q.HeightM;
  if(rank>best){best=rank;out=Anchor{{double(x),double(y),q.HeightM},wetPoint,wetDist,yaw*180./Pi};}
 }
 return out;
}
}
