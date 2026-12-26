#pragma once
#include <cmath>
#include <algorithm>
namespace WildwoodStudio::HanamiMappedWoodland {
inline constexpr double RadiusM=20.,ForwardDot=.55;
inline constexpr unsigned MinimumMature=3,MinimumForward=2;
template<class Site> bool Eligible(const Site& Physical,const Site& Mapped){
 return Physical.Valid&&Mapped.Valid&&Mapped.Biome.Active&&!Physical.Wet&&!Physical.Channel&&!Mapped.Wet&&!Mapped.Channel&&Physical.WaterDepthM>=0.&&Physical.WaterDepthM<=.001&&Mapped.WaterDepthM<=.001&&Physical.NormalZ>=.90&&Physical.Slope<=.42&&Physical.DrainageDistanceM>=1.9&&std::isfinite(Mapped.CanopyPotential+Mapped.Biome.Density+Mapped.Biome.Closure+Mapped.Biome.Grass)&&Mapped.CanopyPotential>=.35&&Mapped.Biome.Density>=.34&&Mapped.Biome.Closure>=.53&&Mapped.Biome.Conifer+Mapped.Biome.Pioneer+Mapped.Biome.YoshinoShare>=.25;
}
template<class Site> double Rank(const Site& P,const Site& M){return Eligible(P,M)?M.CanopyPotential+.40*M.Biome.Closure+.35*M.Biome.Density+.12*P.Moisture-.20*P.Slope:0.;}
inline bool DistinctThreeFamilies(unsigned cherry,unsigned spruce,unsigned aspen){return cherry>0&&spruce>0&&aspen>0;}
struct Count{unsigned Mature=0,Forward=0;void Add(double dx,double dy,double fx,double fy){const double d=std::hypot(dx,dy);if(!std::isfinite(d)||d<=0.||d>RadiusM)return;++Mature;if((dx*fx+dy*fy)/d>=ForwardDot)++Forward;}bool Suitable()const{return Mature>=MinimumMature&&Forward>=MinimumForward;}};
}
