#pragma once
#include "HanamiHumanLandforms.h"
namespace WildwoodStudio::HanamiForestSoilMicrorelief {
namespace G=HanamiTerrainGeomorphology;namespace H=HanamiHumanLandforms;
// Aged soil-history morphology prior, not measured extant uprooted roots or
// simulated treefall. Bounded asymmetric mound/hollow pairs following actual
// dry forest microtopography, independent of cameras/placed props.
inline constexpr double Pitch=2.2,MaxRise=.18,MaxCut=.15,MinDrainage=24.,ProtectedDrainage=20.,MinWaterClearance=5.;
struct Feature{double X=0.,Y=0.,DX=1.,DY=0.,Along=1.,Across=1.,Offset=0.,Rise=0.,Cut=0.;bool Valid=false;};
inline double SoilWeight(double Canopy,double Moisture,double Rock,double Drainage,double Clearance){
 return WildwoodStudio::Smooth(.32,.68,Canopy)*WildwoodStudio::Smooth(.16,.36,Moisture)*(1.-WildwoodStudio::Smooth(.22,.50,Rock))*
 WildwoodStudio::Smooth(MinDrainage,32.,Drainage)*WildwoodStudio::Smooth(MinWaterClearance,8.,Clearance);
}
inline bool Eligible(const AdaptiveQuery& q){
 return q.Valid&&!q.Wet&&!q.Channel&&q.NZ>0.&&q.DrainageM>=MinDrainage&&q.HeightM-q.WaterM>=MinWaterClearance&&
 std::hypot(q.NX,q.NY)/q.NZ<=.38&&q.Canopy>=.32&&q.Moisture>=.16&&q.Rock<.50;
}
inline double FeatureHeight(const Feature& F,double x,double y){
 if(!F.Valid)return 0.;
 const double dx=x-F.X,dy=y-F.Y,u=dx*F.DX+dy*F.DY,v=-dx*F.DY+dy*F.DX;
 // Broad cross-slope aged soil accumulation and shallow, downslope
 // companion depression; support overlaps naturally but the field is bounded.
 const double mound=F.Rise*G::Kernel((u+.22*F.Along)/F.Along,v/F.Across);
 const double hollow=F.Cut*G::Kernel((u-F.Offset)/(.80*F.Along),(v+.15*F.Across)/(.83*F.Across));
 return mound-hollow;
}
struct Design{
 G::RouteProtection Route;bool Frozen=false;int Lo=0,Hi=0,Side=0;std::vector<Feature> Features;std::size_t Admitted=0;
 double operator()(double x,double y)const{
   if(!Route.Valid)return 0.;
   double Protect=1.;for(const auto& s:Route.Strips)Protect=std::min(Protect,WildwoodStudio::Smooth(s.Radius+1.2,s.Radius+3.5,G::Distance({x,y},s.A,s.B)));
   return Protect*(Frozen?H::FrozenFieldFade(x,y):1.);
 }
 double GradeCeiling(double x,double y)const{return std::min(.55,Route.GradeCeiling(x,y));}
 double VertexWeight(const AdaptiveVertex& q)const{
   if(q.Channel||q.NZ<=0.||std::hypot(q.NX,q.NY)/q.NZ>.38)return 0.;
   return SoilWeight(q.Canopy,q.Moisture,q.Rock,q.DrainageM,double(q.HeightM)-q.WaterM);
 }
 double HumanScaleDisplacement(double x,double y,double)const{
   const int cx=int(std::floor(x/Pitch)),cy=int(std::floor(y/Pitch));double Z=0.;
   for(int j=cy-2;j<=cy+2;++j)for(int i=cx-2;i<=cx+2;++i){if(i<Lo||i>Hi||j<Lo||j>Hi)continue;
      Z+=FeatureHeight(Features[std::size_t(j-Lo)*std::size_t(Side)+std::size_t(i-Lo)],x,y);}
   return std::clamp(Z,-MaxCut,MaxRise);
 }
};
inline Design Prepare(const AdaptiveMesh& M,const G::RouteProtection& Route,std::uint64_t Seed){
 Design D;D.Route=Route;D.Frozen=Seed==H::FrozenFieldSeed;
 D.Lo=int(std::floor(-M.HalfExtent()/Pitch))-1;D.Hi=int(std::ceil(M.HalfExtent()/Pitch))+1;D.Side=D.Hi-D.Lo+1;
 D.Features.resize(std::size_t(D.Side)*std::size_t(D.Side));
 if(!Route.Valid)return D;
 for(int j=D.Lo;j<=D.Hi;++j)for(int i=D.Lo;i<=D.Hi;++i){
   const auto K=G::Mix(Seed^G::Mix(std::uint64_t(i))^G::Mix(std::uint64_t(j)^0x534f494c48495354ull));
   const double x=(i+.18+.64*G::Unit(K^1))*Pitch,y=(j+.18+.64*G::Unit(K^2))*Pitch;
   const auto q=M.Query(x,y);if(!Eligible(q)||D(x,y)<=0.)continue;
   const double Weight=SoilWeight(q.Canopy,q.Moisture,q.Rock,q.DrainageM,q.HeightM-q.WaterM);
   if(Weight<.15||G::Unit(K^3)>.35+.55*Weight)continue;
   const double direction=G::Unit(K^4)*6.283185307179586,mag=std::hypot(q.NX,q.NY);
   Feature F;F.Valid=true;F.X=x;F.Y=y;F.DX=mag>.035?q.NX/mag:std::cos(direction);F.DY=mag>.035?q.NY/mag:std::sin(direction);
   F.Along=.62+.36*G::Unit(K^5);F.Across=.92+.43*G::Unit(K^6);F.Offset=.58+.34*G::Unit(K^7);
   F.Rise=(.13+.07*G::Unit(K^8))*(.70+.30*Weight);F.Cut=(.08+.07*G::Unit(K^9))*(.70+.30*Weight);
   // Require an actual safe representative support halo. Per-vertex source
   // weights and exact mesh wet locks remain authoritative within the halo.
   bool safe=true;for(unsigned a=0;a<8;++a){const double Angle=a*.7853981633974483;
      if(!Eligible(M.Query(x+1.7*std::cos(Angle),y+1.7*std::sin(Angle)))){safe=false;break;}}
   if(!safe)continue;
   D.Features[std::size_t(j-D.Lo)*std::size_t(D.Side)+std::size_t(i-D.Lo)]=F;++D.Admitted;
 }
 return D;
}
inline bool Apply(AdaptiveMesh& M,std::uint64_t Seed,const Design& D,G::Stats& S){
 return D.Route.Valid&&D.Admitted>0&&G::Apply(M,Seed,D,S);
}
}
