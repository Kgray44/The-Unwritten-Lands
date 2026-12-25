#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace Radiance::Microclimate
{
// Presentation-only bounded local condensation potential. Shared Weatherglass,
// terrain, water and Living Air stay authoritative. SI at query boundary;
// returned fog controls are normalized UE local-volume density, NOT m^-1.
inline constexpr unsigned MaxVolumes=8;
inline constexpr double GridM=24.,MaxRadiusM=11.,MaxDriftM=1.6;
inline double Sat(double x){return std::clamp(x,0.,1.);}
inline double Smooth(double a,double b,double x){const auto t=Sat((x-a)/(b-a));return t*t*(3.-2.*t);}
inline bool Unit(double x){return std::isfinite(x)&&x>=0.&&x<=1.;}
struct Ground
{
 bool Valid=false,Wet=false;
 double HeightM=0.,WaterM=0.,DepthM=0.,Moisture=0.,CanopyPotential=0.;
};
inline bool Valid(const Ground& g){return g.Valid&&std::isfinite(g.HeightM+g.WaterM+g.DepthM)&&g.DepthM>=0.&&Unit(g.Moisture)&&Unit(g.CanopyPotential)&&(!g.Wet||g.DepthM>.001);}
struct Site
{
 std::uint64_t Id=0;
 double X=0.,Y=0.,SurfaceM=0.,Moisture=0.,CanopyProxy=0.,ConcavityM=0.,WaterDistanceM=40.,RadiusM=0.,Merit=0.;
 bool WaterObserved=false,WetAnchor=false;
};
inline double Surface(const Ground& g){return g.Wet?std::max(g.HeightM,g.WaterM):g.HeightM;}
template<class Sample>
Site Candidate(int GX,int GY,const Sample& sample)
{
 if(GX< -1000||GX>1000||GY< -1000||GY>1000)return {};
 const double X=double(GX)*GridM,Y=double(GY)*GridM;
 const auto Center=sample(X,Y);if(!Valid(Center))return {};
 const auto Pack=[](int a,int b){return (std::uint64_t(std::uint32_t(a+1001))<<32)|std::uint32_t(b+1001);};
 Site S{Pack(GX,GY),X,Y,Surface(Center),Center.Moisture,Center.CanopyPotential,0.,40.,0.,0.,Center.Wet,Center.Wet};
 if(Center.Wet)S.WaterDistanceM=0.;
 // Fixed signed world grid. 8 neighbours at 9m give local land concavity,
 // 8 at 4.5m constrain water proximity and thin-stream access. Distances
 // are conservative observations, not invented nearest point distances.
 constexpr std::array<std::array<double,2>,8> D{{{{1.,0.}},{{0.,1.}},{{-1.,0.}},{{0.,-1.}},{{.707106781,.707106781}},{{-.707106781,.707106781}},{{-.707106781,-.707106781}},{{.707106781,-.707106781}}}};
 double Sum=0.;
 for(double R:{4.5,9.})for(const auto& d:D){
   const auto N=sample(X+d[0]*R,Y+d[1]*R);
   if(!Valid(N))return {};
   if(N.Wet){S.WaterObserved=true;S.WaterDistanceM=std::min(S.WaterDistanceM,R);}
   if(R==9.)Sum+=N.HeightM;
 }
 S.ConcavityM=std::clamp(Sum/8.-Center.HeightM,-4.,4.);
 const double Pool=Smooth(.14,1.1,S.ConcavityM),Water=S.WaterObserved?1.-Smooth(0.,16.,S.WaterDistanceM):0.;
 if(S.Moisture<.27||(!S.WaterObserved&&(Pool<.20||S.CanopyProxy<.38)))return {};
 // A dry convex hillside cannot turn into an atmospheric basin because it
 // has a wet material or high canopy potential. Near water still has vapor.
 if(!S.WaterObserved&&S.ConcavityM<=0.)return {};
 S.RadiusM=std::clamp(7.+2.*Pool+2.*Water,7.,MaxRadiusM);
 S.Merit=.40*Water+.32*Pool+.20*S.Moisture+.08*S.CanopyProxy;
 return S.Merit>.18?S:Site{};
}
inline std::vector<Site> Select(std::vector<Site> C)
{
 C.erase(std::remove_if(C.begin(),C.end(),[](const Site& A){return !A.Id||!std::isfinite(A.Merit+A.X+A.Y+A.SurfaceM+A.RadiusM)||A.RadiusM<7.||A.RadiusM>MaxRadiusM;}),C.end());
 std::sort(C.begin(),C.end(),[](const Site& A,const Site& B){return A.Merit!=B.Merit?A.Merit>B.Merit:A.Id<B.Id;});
 std::vector<Site> S;
 const auto Try=[&](const Site& A){
  for(const auto& B:S)if(A.Id==B.Id||std::hypot(A.X-B.X,A.Y-B.Y)<A.RadiusM+B.RadiusM+2.*MaxDriftM+1.)return false;
  S.push_back(A);return true;
 };
 // Reserve opportunities for both genuinely observed near-water vapour
 // and dry sheltered terrain basins. Do not invent either if absent.
 for(bool Wet:{true,false}){
  unsigned N=0;
  for(const auto& A:C){if(A.WaterObserved!=Wet)continue;if(Try(A)&&++N==3)break;}
 }
 for(const auto& A:C){if(S.size()>=MaxVolumes)break;Try(A);}
 return S;
}
struct Weather
{
 bool Valid=false,TemperatureKnown=false,HumidityKnown=false,CanopyKnown=false,WaterfallKnown=false;
 double Seconds=0.,Wetness=0.,Rain=0.,SunElevationDeg=0.,SolarHeating=0.,WindX=0.,WindY=0.;
 double TemperatureC=0.,RelativeHumidity=0.,CanopyShelter=0.,WaterfallDistanceM=0.;
};
struct Target
{
 double Strength=0.,DriftX=0.,DriftY=0.,HeightFalloff=1.,HeightOffset=-.95;
 bool Valid=false,ObservedHumidity=false,ObservedTemperature=false,ObservedCanopy=false,ObservedWaterfall=false;
};
inline double DewPointC(double temp,double rh)
{
 // Magnus approximation is only used when real owner RH and temperature
 // are available; no manufactured RH from wet soil. RH=0 is a dry limit.
 if(rh<=0.)return -100.;
 const double a=17.62,b=243.12,g=std::log(rh)+a*temp/(b+temp);
 return b*g/(a-g);
}
inline Target Evaluate(const Site& S,const Weather& W)
{
 if(!S.Id||!W.Valid||!std::isfinite(W.Seconds+W.SunElevationDeg+W.WindX+W.WindY)||!Unit(W.Wetness)||!Unit(W.Rain)||!Unit(W.SolarHeating)||
    !Unit(S.Moisture)||!Unit(S.CanopyProxy)||!std::isfinite(S.ConcavityM+S.SurfaceM+S.WaterDistanceM+S.RadiusM)||S.RadiusM<7.||S.RadiusM>MaxRadiusM||
    (W.TemperatureKnown&&(!std::isfinite(W.TemperatureC)||W.TemperatureC< -70.||W.TemperatureC>60.))||
    (W.HumidityKnown&&!Unit(W.RelativeHumidity))||(W.CanopyKnown&&!Unit(W.CanopyShelter))||
    (W.WaterfallKnown&&(!std::isfinite(W.WaterfallDistanceM)||W.WaterfallDistanceM<0.)))return {};
 const double Shelter=W.CanopyKnown?W.CanopyShelter:S.CanopyProxy*.7;
 const double NearWater=S.WaterObserved?1.-Smooth(0.,16.,S.WaterDistanceM):0.;
 const double Concavity=Smooth(.12,1.2,S.ConcavityM);
 const double Supply=Sat(.48*S.Moisture+.36*NearWater+.32*W.Wetness);
 const double Speed=std::hypot(W.WindX,W.WindY);if(Speed>60.)return {};
 // Cooler, concave sheltered sites retain moisture. Actual measured RH and
 // temperature, when supplied, determine saturation deficit. Missing RH uses
 // a conservative optical potential cap and is logged separately, not claimed
 // as observed condensation or a meteorological prediction.
 double Cond=.52;
 if(W.TemperatureKnown&&W.HumidityKnown)Cond=1.-Smooth(.5,5.,std::max(0.,W.TemperatureC-DewPointC(W.TemperatureC,W.RelativeHumidity)));
 else if(W.TemperatureKnown)Cond=.52*(1.-.63*Smooth(12.,25.,W.TemperatureC));
 const double Shade=Sat(.64*Shelter+.36*Concavity);
 const double Sun=Smooth(0.,22.,W.SunElevationDeg);
 const double Heat=Sat(.60*W.SolarHeating+.40*Sun*(1.-Shade));
 const double Dissipation=(1.-.85*Heat)*(1.-.85*Smooth(.35,5.0,Speed));
 const double Altitude=1.-.25*Smooth(25.,160.,S.SurfaceM);
 const double Valley=(.20+.8*Concavity)*(.28+.72*Shelter);
 // Existing shared rain already owns broad fog. Retain damp post-rain
 // local moisture, avoid stacking another opaque local shower.
 const double RainGuard=1.-.68*Smooth(.05,.8,W.Rain);
 const double Cascade=W.WaterfallKnown?.20*(1.-Smooth(1.,12.,W.WaterfallDistanceM)):0.;
 double Strength=Sat(Supply*Cond*Dissipation*Altitude*RainGuard*(.62*NearWater+.72*Valley)+Cascade*RainGuard*(1.-.5*Heat));
 if(!W.HumidityKnown||!W.TemperatureKnown)Strength=std::min(Strength,.46);
 const double D=MaxDriftM*Smooth(.25,3.8,Speed);
 const double Falloff=std::clamp(S.RadiusM/1.7,3.8,6.4);
 return {Strength,Speed>1.e-6?D*W.WindX/Speed:0.,Speed>1.e-6?D*W.WindY/Speed:0.,Falloff,-.95,true,W.HumidityKnown,W.TemperatureKnown,W.CanopyKnown,W.WaterfallKnown};
}
struct State
{
 double Strength=0.,DriftX=0.,DriftY=0.,Seconds=0.;bool Initialized=false;
 bool Advance(const Target& T,double Now){
   if(!std::isfinite(Now)||(Initialized&&Now<Seconds))return false;
   const double Dt=Initialized?std::min(Now-Seconds,10.):0.;
   Seconds=Now;Initialized=true;
   const double TargetStrength=T.Valid?T.Strength:0.;
   if(!Unit(TargetStrength)||(T.Valid&&(!std::isfinite(T.DriftX+T.DriftY)||std::hypot(T.DriftX,T.DriftY)>MaxDriftM+.001)))return false;
   // Render interpolation only; no second weather clock, hidden cloud or
   // evolving humidity. Existing owner timestamp drives gradual dissipation.
   const double B=1.-std::exp(-Dt/(TargetStrength>Strength?5.:12.));
   Strength+=B*(TargetStrength-Strength);
   const double Move=1.-std::exp(-Dt/3.);
   DriftX+=Move*((T.Valid?T.DriftX:0.)-DriftX);DriftY+=Move*((T.Valid?T.DriftY:0.)-DriftY);
   return true;
 }
};
struct Optics{double Radial=0.,Height=0.,Falloff=1.,Offset=-.95,Phase=.58;};
inline Optics Controls(const Site& S,const State& StateValue)
{
 if(!Unit(StateValue.Strength)||S.RadiusM<7.||S.RadiusM>MaxRadiusM)return {};
 // UE5.9 analytic radial center chord integral normalizes to Radial.
 // Sphere bottom hugs the real surface. Height density falls over ~1.7m.
 // Do not claim rendered optical depth or SI extinction before native test.
 return {.012*StateValue.Strength,.070*StateValue.Strength,std::clamp(S.RadiusM/1.7,3.8,6.4),-.95,.58};
}
}
