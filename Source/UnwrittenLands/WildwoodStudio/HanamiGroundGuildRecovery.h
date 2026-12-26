#pragma once
#include "GroundCanopyResponse.h"
namespace WildwoodStudio::HanamiGroundGuildRecovery {
inline constexpr unsigned RootCap=72,TriangleCap=140000,GrassCap=56,FernCap=24,ShrubCap=10;
inline constexpr double GridM=.56,SeamM=.55,MinRootGapM=.25;
struct Guilds{double Grass=0.,Fern=0.,Shrub=0.;};
// One role-specific weighted opportunity, not a second global density
// multiplier. The named map supplies actual local role capacity; existing
// planned crowns supply transmission. Background forest is allowed to have
// viable native vegetation without falsely calling it a cherry-floor district.
template<class Site> Guilds Respond(const Site& H,double Light,double Patch,double Local){
    using Ecology::GroundCurve;using Ecology::GroundUnit;
    if(!H.Valid||!H.Biome.Active||H.Wet||H.Channel||H.WaterDepthM>.001||H.DrainageDistanceM<1.4||H.Slope>.48||H.NormalZ<.90||H.RockPotential>=.58||
        !std::isfinite(Light+Patch+Local+H.Slope+H.Moisture+H.Exposure+H.RockPotential+H.Biome.Grass+H.Biome.Fern+H.Biome.Shrub))return {};
    const double Soil=(1.-GroundCurve(.34,.58,H.RockPotential))*(1.-.65*GroundCurve(.30,.48,H.Slope));
    const double Bed=GroundCurve(.25,.76,Patch)*(.46+.54*GroundUnit(Local));
    const double Open=GroundCurve(.58,.93,Light),Shade=1.-GroundCurve(.34,.64,Light);
    const double MeadowWater=GroundCurve(.16,.46,H.Moisture)*(1.-.68*GroundCurve(.86,.97,H.Moisture));
    const double ForestWater=GroundCurve(.27,.74,H.Moisture);
    const double Margin=GroundCurve(.20,.45,Light)*(1.-GroundCurve(.65,.88,Light));
    // Grass needs open light, a living soil and actual dry drainage. Ferns
    // require humid shelter, while shrubs use intermediate light and deeper
    // moist soil. Different guilds, no claiming shrubs as grass footprint.
    const double Grass=Light>=.58?.92*Open*Soil*Bed*MeadowWater*std::sqrt(GroundUnit(H.Biome.Grass)):0.;
    const double Fern=Light<=.64&&H.Moisture>=.32?.82*Shade*Soil*Bed*ForestWater*std::sqrt(GroundUnit(H.Biome.Fern)):0.;
    const double Shrub=H.Moisture>=.37?.54*Margin*Soil*Bed*ForestWater*std::sqrt(GroundUnit(H.Biome.Shrub)):0.;
    return {Grass,Fern,Shrub};
}
}
