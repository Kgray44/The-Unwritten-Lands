#pragma once
#include "GroundCanopyResponse.h"
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::HanamiSpringHabitat
{
// V8 is a presentation population revision on the exact V7 mapped owner,
// not a new geography, seed or canopy identity. It never changes a root ID.
inline constexpr unsigned SwardTier=2,ShadeCap=32,PerGrassParent=12;
template<class Site> bool Eligible(const Site& H){
    return H.Biome.Active&&std::isfinite(H.Biome.HanamiFloor)&&H.Biome.HanamiFloor>=.65&&
        H.Valid&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.Slope<=.40&&H.NormalZ>=.92&&
        H.RockPotential<.60&&H.DrainageDistanceM>=1.4;
}
template<class Site> bool Meadow(const Site& H,double Light){
    return Eligible(H)&&std::isfinite(Light)&&Light>=.62&&Light<=1.&&H.Moisture>=.22&&H.Biome.Grass>0.;
}
template<class Site> bool Shade(const Site& H,double Light){
    return Eligible(H)&&std::isfinite(Light)&&Light>=0.&&Light<=.66&&H.Moisture>=.32&&H.Biome.Fern>0.;
}
inline double GrassScale(double UnitRoll){return .88+.24*std::clamp(UnitRoll,0.,1.);}
inline double ShadeScale(double UnitRoll){return .86+.10*std::clamp(UnitRoll,0.,1.);}
inline double FernScale(double Original,double Width,double Light,double Roll){
    if(!std::isfinite(Original+Width+Light+Roll)||Original<=0.||Width<=0.||Light<0.||Light>1.)return Original;
    // Keep occasional mature fans, not uniformly oversized carpets. Never
    // enlarge existing native source, preserve the original heel reservation.
    const double Maximum=Roll<.12?1.10:(.70+.24*(1.-Light)+.08*std::clamp(Roll,0.,1.));
    return std::min(Original,std::max(.55,Maximum/Width));
}
}
