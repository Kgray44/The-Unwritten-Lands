#pragma once
#include "HanamiTerrainSubstrate.h"
namespace WildwoodStudio::HanamiArtOpenSubstrate {
// Material opportunity only. This does not change rock/soil physical contacts,
// canopy placement, rooted grass quotas, hydrology or collision.
inline double Meadow(const HanamiTerrainSubstrate::Site& S){
 using namespace HanamiTerrainSubstrate;
 if(!S.Dry||!S.Mapped||!Evaluate(S).Valid)return 0.;
 // Rooted meadow remains stricter; source PBR can represent continuous low
 // cover on moderately sloping soil, including real dry channel shoulders.
 const double Soil=(1.-Smooth(.38,.72,S.Rock))*Smooth(.74,.92,S.NormalZ)*(1.-Smooth(.43,.85,S.Slope));
 const double Light=1.-Smooth(.28,.62,S.Canopy);
 const double Moist=Smooth(.13,.31,S.Moisture);
 const double Drain=Smooth(.20,1.40,S.DrainageM);
 const double Prior=Smooth(.10,.44,S.Grass);
 return std::clamp(Soil*Light*Moist*Drain*Prior,0.,1.);
}
}
