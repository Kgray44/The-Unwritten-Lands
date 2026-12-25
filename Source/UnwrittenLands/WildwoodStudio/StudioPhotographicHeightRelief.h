#pragma once
#include "StudioDuffBeds.h"
#include "StudioTerrain.h"
#include <array>
#include <vector>
#include <limits>

namespace WildwoodStudio::PhotographicRelief {
// The true scanner map provides RELATIVE relief, not measured metric depth.
// This 18mm maximum is a deliberately bounded authored visual veneer;
// physical terrain, collision, hydrology and canonical contact remain unchanged.
inline constexpr double TileM=3.001,PatchM=1.20,CellM=2.,NearM=12.,MaxRiseM=.018,MinClearM=.0015,PlaneToleranceM=.004;
inline constexpr unsigned Steps=40,PerTileCap=4,NearPatchCap=32,TriangleCap=NearPatchCap*Steps*Steps*2;
struct Vertex {double X,Y,Z,U,V,Moisture,Canopy,Rock,Exposure,ActualFloor,NormalizedHeight;};
// Optional real already-accepted root/deadfall/stump envelopes supplied
// by the owner, not generated fake structure. Clearance is still mandatory.
struct Shelter {std::uint64_t Id;unsigned Kind;double X,Y,Radius;};
struct Candidate {std::uint64_t Id;int TX,TY;double X,Y,Rank;std::uint64_t ParentId=0;unsigned ParentKind=0;};
struct Patch {Candidate Anchor;std::vector<Vertex> Vertices;std::vector<unsigned> Indices;double SurfaceEnvelopeM2=0.,MaxRise=0.;};
inline bool Habit(const TerrainSample& h){
 return h.Valid&&!h.Wet&&!h.Channel&&h.WaterDepthM<=.001&&h.NormalZ>=.92&&h.Slope<=.38&&h.Moisture>=.24&&h.CanopyPotential>=.26&&h.RockPotential<=.48;
}
inline double Frac(double x){return x-std::floor(x);}
inline double RawToAuthoredRelief(double raw){
 // Percentile remap from exact existing 16bit forest_leaves_02 height data:
 // p1=11511, p99=49126 of 65535. No absolute metre calibration exists.
 return MaxRiseM*DuffBeds::Sat((raw*65535.-11511.)/(49126.-11511.));
}
template<class Sample,class Clear>
std::vector<Candidate> SelectNearby(std::uint64_t seed,double focusX,double focusY,const Sample& sample,const Clear& clear,const std::vector<Shelter>& shelters={}){
 if(!std::isfinite(focusX+focusY)||std::abs(focusX)>10000.||std::abs(focusY)>10000.)return {};
 const int a=int(std::floor((focusX-NearM)/CellM)),b=int(std::floor((focusX+NearM)/CellM)),c=int(std::floor((focusY-NearM)/CellM)),d=int(std::floor((focusY+NearM)/CellM));
 std::vector<Candidate> all;
 for(int y=c;y<=d;++y)for(int x=a;x<=b;++x){
  const auto id=Mix64(seed^Mix64(std::uint64_t(std::int64_t(x))+0x7adb3a11ull)^Mix64(std::uint64_t(std::int64_t(y))+0x939cc748ull));if(!id)continue;
  const auto u=[&](unsigned i){return double(Mix64(id^i)>>11)/9007199254740992.;};
  const double px=CellM*x+1.+.36*(u(1)-.5),py=CellM*y+1.+.36*(u(2)-.5);
  const double dist=std::hypot(px-focusX,py-focusY);
  if(dist+PatchM*.7071067812>NearM||!clear(px,py,.85))continue;
  const auto h=sample(px,py);if(!Habit(h))continue;
  const double mask=DuffBeds::Coverage(px,py,h.Moisture,h.CanopyPotential,h.RockPotential,h.Exposure);
  if(mask<.72)continue;
  double bonus=0.;std::uint64_t parent=0;unsigned kind=0;
  for(const auto& old:shelters){
   if(!old.Id||old.Kind<1||old.Kind>3||!std::isfinite(old.X+old.Y+old.Radius)||old.Radius<=0.||old.Radius>5.)continue;
   const double gap=std::hypot(px-old.X,py-old.Y)-old.Radius;
   // Retained duff collects beyond real physical root/wood envelopes;
   // never overlap or pretend a new root exists under the patch.
   if(gap<.85||gap>2.5)continue;
   const double score=.25*(1.-(gap-.85)/1.65);
   if(score>bonus||(score==bonus&&old.Id<parent)){bonus=score;parent=old.Id;kind=old.Kind;}
  }
  all.push_back({id,int(std::floor(px/16.)),int(std::floor(py/16.)),px,py,1.7*mask-.035*dist+.05*u(3)+bonus,parent,kind});
 }
 std::sort(all.begin(),all.end(),[](const Candidate& x,const Candidate& y){return x.Rank!=y.Rank?x.Rank>y.Rank:x.Id<y.Id;});
 std::vector<Candidate> selected;
 for(const auto& q:all){unsigned count=0;for(const auto& old:selected)count+=old.TX==q.TX&&old.TY==q.TY;
  if(count>=PerTileCap)continue;
  selected.push_back(q);if(selected.size()>=NearPatchCap)break;
 }
 return selected;
}
template<class Sample,class Clear,class RawHeight>
Patch Build(const Candidate& q,const Sample& sample,const Clear& clear,const RawHeight& height){
 Patch p;p.Anchor=q;
 if(!q.Id||!std::isfinite(q.X+q.Y)||!clear(q.X,q.Y,.85))return p;
 constexpr unsigned Side=Steps+1;constexpr double Step=PatchM/Steps;constexpr double Pad=PatchM*.5;
 std::array<int,Side*Side> index;index.fill(-1);
 for(unsigned iy=0;iy<Side;++iy)for(unsigned ix=0;ix<Side;++ix){
  const double x=q.X-Pad+ix*Step,y=q.Y-Pad+iy*Step;const auto h=sample(x,y);
  if(!Habit(h)||!clear(x,y,.025))continue;
  const double bed=DuffBeds::Coverage(x,y,h.Moisture,h.CanopyPotential,h.RockPotential,h.Exposure);
  if(bed<.64)continue;
  // Irregular feathered margins and original material world UV0. The source
  // height and photographed PBR share the same 3.001m tile scale.
  const double edge=std::min({ix*Step,iy*Step,(Steps-ix)*Step,(Steps-iy)*Step});
  const auto raw=height(Frac(x/TileM),Frac(y/TileM));
  if(!std::isfinite(raw)||raw<0.||raw>1.)return Patch{};
  const double layer=DuffBeds::Smooth(.64,.88,bed)*DuffBeds::Smooth(0.,.12,edge);
  const double rise=MinClearM+layer*(1.-MinClearM/MaxRiseM)*RawToAuthoredRelief(raw);
  index[iy*Side+ix]=int(p.Vertices.size());p.MaxRise=std::max(p.MaxRise,rise);
  p.Vertices.push_back({x,y,h.HeightM+rise,x*.5,y*.5,h.Moisture,h.CanopyPotential,h.RockPotential,h.Exposure,h.HeightM,raw});
 }
 const auto triangle=[&](int a,int b,int c){
  if(a<0||b<0||c<0)return;
  const auto& v=p.Vertices[unsigned(a)];const auto& w=p.Vertices[unsigned(b)];const auto& z=p.Vertices[unsigned(c)];
  // No bridging a terrain triangle seam, water edge, route or physical obstacle.
  const auto supported=[&](double t,double u,double vv){
   const double x=t*v.X+u*w.X+vv*z.X,y=t*v.Y+u*w.Y+vv*z.Y;const auto h=sample(x,y);
   const double plane=t*v.ActualFloor+u*w.ActualFloor+vv*z.ActualFloor;
   return Habit(h)&&clear(x,y,.025)&&std::abs(h.HeightM-plane)<=PlaneToleranceM;
  };
  if(!supported(.5,.5,0.)||!supported(0.,.5,.5)||!supported(.5,0.,.5)||!supported(1./3.,1./3.,1./3.))return;
  p.Indices.insert(p.Indices.end(),{unsigned(a),unsigned(b),unsigned(c)});p.SurfaceEnvelopeM2+=Step*Step*.5;
 };
 for(unsigned y=0;y<Steps;++y)for(unsigned x=0;x<Steps;++x){
  const auto a=index[y*Side+x],b=index[y*Side+x+1],c=index[(y+1)*Side+x],d=index[(y+1)*Side+x+1];
  triangle(a,c,b);triangle(b,c,d); // UE front-face winding; upward normal
 }
 // A tiny orphaned fragment is neither worthwhile nor visually coherent.
 if(p.SurfaceEnvelopeM2<.30)return Patch{};
 return p;
}
}
