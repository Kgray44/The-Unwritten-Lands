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
enum class ThinSheetReject:unsigned char {None,Source,Center,DryDrainage,EndpointSlope,EndpointClearance,SupportInterval,VisibleRelief,FittedPlane,Count};
// ShoreArt source fit must sit slightly inside real native contact limits.
// Observed 0ddb actual rim 0.010000/0.010001m, component/world hit exactly
// same surface; 0.1mm source headroom only, NOT a looser native gate.
inline constexpr double ShoreSeatInteriorMarginM=.0001;
struct ThinSheetFitOptions {double Scale=1.;bool StrictDryDrainage=false,FittedPlane=false;};
struct ThinSheetSeat {
 bool Valid=false;double Z=0.,MaxRimGap=0.,MaxBurial=0.,MaxVisibleCrest=0.;
 unsigned VisibleInterior=0,Interior=0,Rim=0;
 ThinSheetAxis XAxis,YAxis,Normal;
 ThinSheetReject Reject=ThinSheetReject::Source;double SupportDeficitM=0.;
};
// Independent visual-only gravel source support. No material or mesh
// deformation, no physics changes. Actual tangent rigid transform + vertical
// fit; open sheet may have real interior relief but must retain rim contact.
template<class Sample,class Clear> ThinSheetSeat SeatOpenGravel(const NativeEnvelope& env,const std::vector<ThinSheetPoint>& points,double x,double y,double yaw,const Sample& sample,const Clear& clear,ThinSheetFitOptions Options={}){
 ThinSheetSeat out;if(!ReferenceEnvelope(Form::GravelSheet,env)||points.size()<64||points.size()>361||!std::isfinite(x+y+yaw+Options.Scale))return out;
 // Only the explicitly scoped authentic dry shore can use bounded uniform
 // size variation and multipoint local-plane fit. Original source remains
 // proved at native scale; no vertex deformation or independent axis scaling.
 if(Options.Scale<.75||Options.Scale>1.||(!Options.StrictDryDrainage&&(Options.Scale!=1.||Options.FittedPlane)))return out;
 const auto Physical=[&](const auto& q){
  if(!q.Valid||q.Wet||q.Channel||q.DepthM>.001||(Options.StrictDryDrainage&&q.DrainageM<=.35))return ThinSheetReject::DryDrainage;
  if(q.NZ<=.02||std::hypot(q.NX,q.NY)/q.NZ>.25)return ThinSheetReject::EndpointSlope;
  return ThinSheetReject::None;
 };
 const auto Valid=[&](const auto& q,double X,double Y){
  out.Reject=Physical(q);if(out.Reject!=ThinSheetReject::None)return false;
  if(!clear(X,Y)){out.Reject=ThinSheetReject::EndpointClearance;return false;}return true;
 };
 const auto center=sample(x,y);if(!Valid(center,x,y))return out;
 auto n=Unit({center.NX,center.NY,center.NZ});const ThinSheetAxis h{std::cos(yaw),std::sin(yaw),0.};
 if(Options.FittedPlane){
  // Bounded actual terrain samples from occupied source columns (not a
  // fabricated smooth plane), regression only proposes an orientation. All
  // occupied transformed endpoints must still independently satisfy contact.
  double N=0.,SX=0.,SY=0.,SZ=0.,XX=0.,XY=0.,YY=0.,XZ=0.,YZ=0.;
  const std::size_t Step=std::max<std::size_t>(1,points.size()/24);
  for(std::size_t I=0;I<points.size();I+=Step){
   const auto& C=points[I].Surface;
   const double DX=(h.X*C.X-h.Y*C.Y)*Options.Scale,DY=(h.Y*C.X+h.X*C.Y)*Options.Scale;
   const auto G=sample(x+DX,y+DY);out.Reject=Physical(G);if(out.Reject!=ThinSheetReject::None)return out;
   const double Z=G.HeightM-center.HeightM;if(!std::isfinite(Z)){out.Reject=ThinSheetReject::FittedPlane;return out;}
   N+=1.;SX+=DX;SY+=DY;SZ+=Z;XX+=DX*DX;XY+=DX*DY;YY+=DY*DY;XZ+=DX*Z;YZ+=DY*Z;
  }
  if(N<12.){out.Reject=ThinSheetReject::FittedPlane;return out;}
  XX-=SX*SX/N;XY-=SX*SY/N;YY-=SY*SY/N;XZ-=SX*SZ/N;YZ-=SY*SZ/N;
  const double Det=XX*YY-XY*XY;if(Det<=1.e-8){out.Reject=ThinSheetReject::FittedPlane;return out;}
  const double GX=(XZ*YY-YZ*XY)/Det,GY=(YZ*XX-XZ*XY)/Det;
  if(!std::isfinite(GX+GY)||std::hypot(GX,GY)>.25){out.Reject=ThinSheetReject::FittedPlane;return out;}
  n=Unit({-GX,-GY,1.});
 }
 const auto ay=Unit(Cross(n,h));const auto ax=Unit(Cross(ay,n));out.XAxis=ax;out.YAxis=ay;out.Normal=n;
 if(n.Z<=.9){out.Reject=ThinSheetReject::Center;return out;}
 struct Pair {double L=0.,H=0.;bool Rim=false;};std::vector<Pair> offsets;offsets.reserve(points.size());
 const double Margin=Options.StrictDryDrainage?ShoreSeatInteriorMarginM:0.;
 double lo=-1.e9,hi=1.e9;
 for(const auto& pt:points){
  const auto& c=pt.Surface;
  if(!std::isfinite(c.X+c.Y+c.Lower+c.Upper)||c.Upper<c.Lower){out.Reject=ThinSheetReject::Source;return out;}
  const auto sampleEndpoint=[&](double z,double& offset){
   const double X=x+Options.Scale*(ax.X*c.X+ay.X*c.Y+n.X*z),Y=y+Options.Scale*(ax.Y*c.X+ay.Y*c.Y+n.Y*z);
   const auto q=sample(X,Y);if(!Valid(q,X,Y))return false;
   offset=q.HeightM-Options.Scale*(ax.Z*c.X+ay.Z*c.Y+n.Z*z);
   if(!std::isfinite(offset)){out.Reject=ThinSheetReject::Source;return false;}return true;
  };
  Pair v;v.Rim=pt.Rim;if(!sampleEndpoint(c.Lower,v.L)||!sampleEndpoint(c.Upper,v.H))return out;
  // Maximum visible crest 10cm; maximum concealed lower surface 3cm.
  // Actual source rim at most 1cm above terrain. No volume assumed.
  lo=std::max(lo,v.L-(.03-Margin));hi=std::min(hi,v.H+(.10-Margin));
  if(pt.Rim){hi=std::min(hi,v.H+(.01-Margin));++out.Rim;}else ++out.Interior;
  offsets.push_back(v);
 }
 if(lo>hi||out.Rim<12||out.Interior<24){out.Reject=ThinSheetReject::SupportInterval;out.SupportDeficitM=std::max(0.,lo-hi);return out;}
 out.Z=hi;
 for(const auto& v:offsets){
  out.MaxBurial=std::max(out.MaxBurial,v.L-out.Z);
  out.MaxVisibleCrest=std::max(out.MaxVisibleCrest,out.Z-v.H);
  if(v.Rim)out.MaxRimGap=std::max(out.MaxRimGap,out.Z-v.H);
  else if(out.Z-v.H>=.003+Margin)++out.VisibleInterior;
 }
 if(out.VisibleInterior*2<out.Interior||out.MaxRimGap>.01000001||out.MaxBurial>.03000001||out.MaxVisibleCrest>.10000001){out.Reject=ThinSheetReject::VisibleRelief;return out;}
 out.Valid=true;out.Reject=ThinSheetReject::None;return out;
}
}
