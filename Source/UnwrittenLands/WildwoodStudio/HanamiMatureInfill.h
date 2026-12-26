#pragma once
#include "GroundCanopyResponse.h"
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::HanamiMatureInfill {
inline constexpr unsigned TileCap=4;
inline constexpr double CellM=8.,MaximumOffsetM=1.15,MinSpacingM=4.4,SeatRadiusM=.60,MaxSeatResidualM=.08;
static_assert(CellM-2.*MaximumOffsetM>MinSpacingM);
struct Guild {double Conifer=0.,Pioneer=0.,Chance=0.;};
template<class Site> Guild Respond(const Site& s,double grove){
 using Ecology::GroundCurve;using Ecology::GroundUnit;
 if(!s.Valid||!s.Biome.Active||s.Wet||s.Channel||s.WaterDepthM<0.||s.WaterDepthM>.001||s.Slope<0.||s.Slope>.35||s.NormalZ<.93||s.DrainageDistanceM<1.9||s.Moisture<.25||s.Moisture>.94||s.RockPotential>.52||s.CanopyPotential<.28||s.Biome.Density<.18||s.Biome.Closure<.38||s.Biome.SignatureGroveIntent>.35||s.Biome.SignatureCore>.18||!std::isfinite(grove+s.CanopyPotential+s.Biome.Density+s.Biome.Closure+s.Biome.Conifer+s.Biome.Pioneer))return {};
 // Existing mapped conifer and pioneer only. Never transfer unavailable
 // mature hardwood, wetwood or the native Yoshino signature stock.
 const double conifer=GroundUnit(s.Biome.Conifer)*(1.-.55*GroundCurve(.76,.94,s.Moisture));
 const double pioneer=GroundUnit(s.Biome.Pioneer)*GroundCurve(.25,.48,s.Moisture)*(1.-.55*GroundCurve(.82,.94,s.Moisture));
 const double bound=conifer+pioneer;if(bound<.12)return {};
 const double habitat=GroundCurve(.18,.58,s.Biome.Density)*GroundCurve(.38,.85,s.Biome.Closure)*GroundCurve(.28,.70,s.CanopyPotential);
 const double soil=(1.-GroundCurve(.24,.52,s.RockPotential))*(1.-.45*GroundCurve(.20,.35,s.Slope));
 const double patch=GroundCurve(.18,.78,grove);
 return {conifer,pioneer,std::clamp((.12+.88*habitat)*(.28+.72*patch)*soil*std::sqrt(bound),0.,.94)};
}
}
