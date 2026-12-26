#pragma once
#include "GroundCanopyResponse.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace WildwoodStudio::HanamiLushGuild {
inline constexpr unsigned ExtraRoots=96,ExtraTriangles=100000,GridN=64;
inline constexpr double Pixel=.25,Target=.27;
struct Guild {double Grass=0.,Fern=0.,Shrub=0.;};
// Moist *dry* bank is biologically rich, not water or an invented wetland asset.
// These are tunable authored envelopes, no claim of botanical calibration.
template<class Site> Guild Respond(const Site& h,double light,double patch){
 using Ecology::GroundCurve;using Ecology::GroundUnit;
 if(!h.Valid||!h.Biome.Active||h.Wet||h.Channel||h.WaterDepthM<0.||h.WaterDepthM>.001||h.Slope<0.||h.Slope>.48||h.NormalZ<.90||h.RockPotential>=.61||!std::isfinite(light+patch+h.Moisture+h.Exposure+h.RockPotential+h.DrainageDistanceM)||light<0.||light>1.||patch<0.||patch>1.)return {};
 const double soil=(1.-GroundCurve(.32,.61,h.RockPotential))*(1.-.6*GroundCurve(.28,.48,h.Slope));
 const double bed=.18+.82*GroundCurve(.28,.75,patch); // coherent colonies with genuine gaps
 const double moisture=GroundCurve(.18,.48,h.Moisture),humid=GroundCurve(.38,.71,h.Moisture);
 const double shade=1.-GroundCurve(.40,.79,light),open=GroundCurve(.48,.90,light),edge=GroundCurve(.16,.38,light)*(1.-GroundCurve(.70,.94,light));
 const double moistBank=humid*(1.-GroundCurve(.35,.80,h.Exposure))*GroundCurve(.52,.85,h.CanopyPotential);
 // At fixed site, grass increases with light; saturated dry soil remains fern
 // habitat rather than turning into carpet grass. Ferns can also occupy sheltered banks.
 const double grass=soil*bed*moisture*open*(1.-.84*GroundCurve(.78,.98,h.Moisture))*std::sqrt(GroundUnit(h.Biome.Grass));
 const double fern=soil*bed*humid*std::max(shade,.45*moistBank)*std::sqrt(GroundUnit(h.Biome.Fern));
 const double shrub=soil*bed*humid*edge*.54*std::sqrt(GroundUnit(h.Biome.Shrub));
 return {grass,fern,shrub};
}
struct Mask {std::array<bool,GridN*GridN> Eligible{},Covered{};unsigned Count=0,Cover=0;
 void AddEligible(unsigned i){if(i<Eligible.size()&&!Eligible[i]){Eligible[i]=true;++Count;}}
 unsigned Goal()const{return unsigned(std::ceil(double(Count)*Target));}
 template<class Fn> unsigned Ellipse(double x,double y,double rx,double ry,double yaw,Fn fn)const{
  if(!std::isfinite(x+y+rx+ry+yaw)||rx<=0.||ry<=0.)return 0;
  const double r=std::hypot(rx,ry),co=std::cos(yaw),si=std::sin(yaw);unsigned n=0;
  const int i0=std::max(0,int(std::floor((x-r)/Pixel))),i1=std::min(int(GridN)-1,int(std::floor((x+r)/Pixel)));
  const int j0=std::max(0,int(std::floor((y-r)/Pixel))),j1=std::min(int(GridN)-1,int(std::floor((y+r)/Pixel)));
  for(int j=j0;j<=j1;++j)for(int i=i0;i<=i1;++i){const double dx=(i+.5)*Pixel-x,dy=(j+.5)*Pixel-y,a=(co*dx+si*dy)/rx,b=(-si*dx+co*dy)/ry;const unsigned k=unsigned(j)*GridN+unsigned(i);if(a*a+b*b<=1.&&Eligible[k]&&!Covered[k]){++n;fn(k);}}
  return n;
 }
 unsigned Gain(double x,double y,double a,double b,double yaw)const{return Ellipse(x,y,a,b,yaw,[](unsigned){});}
 unsigned Mark(double x,double y,double a,double b,double yaw){const unsigned n=Ellipse(x,y,a,b,yaw,[&](unsigned k){Covered[k]=true;});Cover+=n;return n;}
};
}
