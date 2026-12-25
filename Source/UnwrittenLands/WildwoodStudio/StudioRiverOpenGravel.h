#pragma once
#include "StudioRiverNativeForms.h"
#include <algorithm>
namespace WildwoodStudio::RiverSuccession {
// Open surface scan, NOT a solid envelope or collision proxy. Grid points are
// original native source triangle hits (including single-sided hits). A visual
// sheet may overlap the physical substrate; its actual perimeter cannot float.
struct ThinSheetPoint {OccupiedColumn Surface;bool Rim=false;};
inline std::vector<ThinSheetPoint> MarkNativeSheetRim(const std::vector<OccupiedColumn>& hits,const NativeEnvelope& env){
 std::vector<ThinSheetPoint> out;
 if(!ReferenceEnvelope(Form::GravelSheet,env)||hits.size()<64||hits.size()>361)return out;
 const double dx=env.SpanXM/19.,dy=env.SpanYM/19.;
 for(const auto& p:hits){
  if(!std::isfinite(p.X+p.Y+p.Lower+p.Upper)||p.Upper<p.Lower||p.Upper-p.Lower>.035)return {};
  bool adjacent[4]={false,false,false,false};
  for(const auto& q:hits){
   const double x=q.X-p.X,y=q.Y-p.Y;
   if(std::abs(y)<dy*.08&&std::abs(x-dx)<dx*.08)adjacent[0]=true;
   if(std::abs(y)<dy*.08&&std::abs(x+dx)<dx*.08)adjacent[1]=true;
   if(std::abs(x)<dx*.08&&std::abs(y-dy)<dy*.08)adjacent[2]=true;
   if(std::abs(x)<dx*.08&&std::abs(y+dy)<dy*.08)adjacent[3]=true;
  }
  out.push_back({p,!(adjacent[0]&&adjacent[1]&&adjacent[2]&&adjacent[3])});
 }
 if(std::count_if(out.begin(),out.end(),[](const ThinSheetPoint& p){return p.Rim;})<12)return {};
 return out;
}
struct ThinSheetAxis {double X=0.,Y=0.,Z=0.;};
inline ThinSheetAxis Cross(ThinSheetAxis a,ThinSheetAxis b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
inline ThinSheetAxis Unit(ThinSheetAxis v){const double n=std::sqrt(v.X*v.X+v.Y*v.Y+v.Z*v.Z);return n>1.e-8?ThinSheetAxis{v.X/n,v.Y/n,v.Z/n}:ThinSheetAxis{};}
struct ThinSheetSeat {
 bool Valid=false;double Z=0.,MaxRimGap=0.,MaxBurial=0.,MaxVisibleCrest=0.;
 unsigned VisibleInterior=0,Interior=0,Rim=0;
 ThinSheetAxis XAxis,YAxis,Normal;
};
// Independent visual-only gravel source support. No material or mesh
// deformation, no physics changes. Actual tangent rigid transform + vertical
// fit; open sheet may have real interior relief but must retain rim contact.
template<class Sample,class Clear> ThinSheetSeat SeatOpenGravel(const NativeEnvelope& env,const std::vector<ThinSheetPoint>& points,double x,double y,double yaw,const Sample& sample,const Clear& clear){
 ThinSheetSeat out;if(!ReferenceEnvelope(Form::GravelSheet,env)||points.size()<64||points.size()>361||!std::isfinite(x+y+yaw))return out;
 const auto valid=[&](const auto& q,double X,double Y){return q.Valid&&!q.Wet&&!q.Channel&&q.DepthM<=.001&&q.NZ>.02&&std::hypot(q.NX,q.NY)/q.NZ<=.25&&clear(X,Y);};
 const auto center=sample(x,y);if(!valid(center,x,y))return out;
 const auto n=Unit({center.NX,center.NY,center.NZ});const ThinSheetAxis h{std::cos(yaw),std::sin(yaw),0.};
 const auto ay=Unit(Cross(n,h));const auto ax=Unit(Cross(ay,n));out.XAxis=ax;out.YAxis=ay;out.Normal=n;
 if(n.Z<=.9)return {};
 struct Pair {double L=0.,H=0.;bool Rim=false;};std::vector<Pair> offsets;offsets.reserve(points.size());
 double lo=-1.e9,hi=1.e9;
 for(const auto& pt:points){
  const auto& c=pt.Surface;
  if(!std::isfinite(c.X+c.Y+c.Lower+c.Upper)||c.Upper<c.Lower)return {};
  const auto sampleEndpoint=[&](double z,double& offset){
   const double X=x+ax.X*c.X+ay.X*c.Y+n.X*z,Y=y+ax.Y*c.X+ay.Y*c.Y+n.Y*z;
   const auto q=sample(X,Y);if(!valid(q,X,Y))return false;
   offset=q.HeightM-(ax.Z*c.X+ay.Z*c.Y+n.Z*z);return std::isfinite(offset);
  };
  Pair v;v.Rim=pt.Rim;if(!sampleEndpoint(c.Lower,v.L)||!sampleEndpoint(c.Upper,v.H))return {};
  // Maximum visible crest 10cm; maximum concealed lower surface 3cm.
  // Actual source rim at most 1cm above terrain. No volume assumed.
  lo=std::max(lo,v.L-.03);hi=std::min(hi,v.H+.10);
  if(pt.Rim){hi=std::min(hi,v.H+.01);++out.Rim;}else ++out.Interior;
  offsets.push_back(v);
 }
 if(lo>hi||out.Rim<12||out.Interior<24)return {};
 out.Z=hi;
 for(const auto& v:offsets){
  out.MaxBurial=std::max(out.MaxBurial,v.L-out.Z);
  out.MaxVisibleCrest=std::max(out.MaxVisibleCrest,out.Z-v.H);
  if(v.Rim)out.MaxRimGap=std::max(out.MaxRimGap,out.Z-v.H);
  else if(out.Z-v.H>=.003)++out.VisibleInterior;
 }
 if(out.VisibleInterior*2<out.Interior||out.MaxRimGap>.01000001||out.MaxBurial>.03000001||out.MaxVisibleCrest>.10000001)return {};
 out.Valid=true;return out;
}
}
