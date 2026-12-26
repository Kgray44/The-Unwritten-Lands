#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::SharedCanopyAir {
// Physical authored crown-envelope proxy, NOT measured optical transmittance or CFD.
// Tile halo is five by five; exact snapshot capture rejects any crown envelope
// reaching >=32m beyond its actual registered root's XY coordinate.
inline constexpr int Halo=2;inline constexpr double TileM=16.,MaximumReachM=31.99;
struct Crown{std::uint64_t Id=0;double X=0.,Y=0.,Width=0.,Depth=0.,Height=0.,Cos=1.,Sin=0.,Opacity=0.;bool ExactShortYoung=false;};
struct Sample{bool Known=false;double Shade=0.,HeightM=1.;std::uint64_t Revision=0,Roster=0;unsigned Crowns=0;double MeasuredHeightM=0.;};
inline bool Valid(const Crown& C){return C.Id&&std::isfinite(C.X+C.Y+C.Width+C.Depth+C.Height+C.Cos+C.Sin+C.Opacity)&&C.Width>0.&&C.Depth>0.&&(C.Height>=1.||(C.ExactShortYoung&&C.Height>=.5))&&C.Height<=100.&&C.Opacity>=0.&&C.Opacity<=1.&&std::abs(C.Cos*C.Cos+C.Sin*C.Sin-1.)<.0001;}
inline bool RootReach(const Crown& C,double X,double Y){return Valid(C)&&std::isfinite(X+Y)&&std::hypot(C.X-X,C.Y-Y)+.675*std::max(C.Width,C.Depth)<=MaximumReachM;}
inline double Curve(double A,double B,double X){const double T=std::clamp((X-A)/(B-A),0.,1.);return T*T*(3.-2.*T);}
inline double Influence(const Crown& C,double X,double Y){
 const double DX=X-C.X,DY=Y-C.Y,Reach=.675*std::max(C.Width,C.Depth);if(std::abs(DX)>=Reach||std::abs(DY)>=Reach)return 0.;
 const double U=(DX*C.Cos+DY*C.Sin)/(.5*C.Width),V=(-DX*C.Sin+DY*C.Cos)/(.5*C.Depth);
 return C.Opacity*(1.-Curve(.42,1.35,std::sqrt(U*U+V*V)));
}
struct Accum{
 double Transmission=1.,HeightSum=0.,Weight=0.;unsigned Count=0;bool Complete=true;
 void Add(const Crown& C,double X,double Y){if(!Valid(C)){Complete=false;return;}const double W=Influence(C,X,Y);if(W<=0.)return;Transmission*=1.-W;HeightSum+=W*C.Height;Weight+=W;++Count;}
 Sample Finish(bool HaloResident,std::uint64_t Revision,std::uint64_t Roster)const{
  if(!Complete||!HaloResident||!Revision||!Roster)return {};
  // The shared atmospheric model explicitly admits effective shelter heights
  // >=1m. Keep the genuine measured short crown in the roster/weighted shade,
  // and distinguish its measured source height from that model floor.
  const double Measured=Weight>0.?HeightSum/Weight:0.;
  return {true,std::clamp(1.-Transmission,0.,1.),Weight>0.?std::clamp(Measured,1.,100.):1.,Revision,Roster,Count,Measured};
 }
};
}
