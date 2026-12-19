#pragma once
#include "StandPressure.h"
#include "../Biosphere/Woodland.h"

namespace Verdant::Ecoregions::Regional
{
using Ground=Biosphere::Woodland::Floor;
// Post-placement. Source strengths are from the actual standing parents.
// Retain the original floor and apply only to a temporary presentation copy.
struct Surface
{
    double Fronds,Short,Bank;
};
inline Surface Plants(const Community& C,const Ground& G)
{
    using Coast::Ramp;
    const double Open=C.Weight(Family::Meadow)+C.Weight(Family::Clearing);
    const double Room=(1.-Ramp(.06,.48,Open))*
        (1.-Ramp(.04,.52,C.Weight(Family::Dune)+C.Weight(Family::RockyCoast)));
    const double WaterMargin=Ramp(.12,.68,C.Weight(Family::Marsh)+C.Weight(Family::Riparian));
    const double Damp=Ramp(.23,.66,C.Moisture);
    const double Hardwood=Ramp(.02,.43,G.Leaves+.36*G.Duff);
    const double Bank=Room*WaterMargin*Damp*(1.-C.Salt);
    const double Fronds=Room*Ramp(.06,.60,G.Shade+.35*G.Moss)*(.25+.75*Damp)*
        (.37+.63*Hardwood)*(1.-.72*C.Exposure);
    const double Alpine=Ramp(.16,.64,C.Weight(Family::Alpine)+C.Weight(Family::Subalpine));
    return {std::max(Fronds,.78*Bank),Room*Ramp(.07,.61,G.Needles+G.Duff+Alpine*C.Exposure),Bank};
}

inline Ground Deposits(const Community& C,const Ground& G,double Bedrock)
{
    if (!Detail::Fraction(Bedrock)) return G;
    Ground Out=G;
    const double Damp=C.Moisture*(.32+.68*G.Shade);
    const double Leaf=Coast::Ramp(.01,.48,G.Leaves);
    const double Mat=Coast::Ramp(.01,.48,G.Needles);
    const double Hold=Damp*(1.-.73*C.Exposure);
    // Saturating gain never invents a litter channel on bare rock.
    auto Boost=[](double V,double Gain){return std::min(1.,V+Gain*V*(1.-V));};
    Out.Duff=Boost(G.Duff,1.48*Hold*(.26+.74*Leaf)*(1.-Bedrock));
    Out.Moss=Boost(G.Moss,1.65*Damp*(.32+.38*Bedrock+.30*Mat));
    return Out;
}

struct Weather
{
    double Shelter,Moisture,Sun,Insects,Release;
};
inline std::optional<Weather> Airborne(const Community& C,const Ground& G,double Wet,
    double Rain,double Gust,double SpeedMps,bool Daylight,bool Water)
{
    using Coast::Ramp;
    using Detail::Clamp;
    if (!Detail::Fraction(Wet) || !Detail::Fraction(Rain) || !Detail::Fraction(Gust) ||
        !std::isfinite(SpeedMps) || SpeedMps<0.) return {};
    const double Shelter=Clamp(.42*C.Shelter+.43*G.Shade+.15*G.Regrowth);
    const double Moisture=Clamp(.42*C.Humidity+.26*C.Moisture+.20*Wet+.12*G.Moss);
    const double Sun=Daylight ? G.Sun*(.35+.65*C.Solar)*(1.-.75*Rain) : 0.;
    const double Wind=SpeedMps*(1.-.62*Shelter);
    const double Calm=1.-Ramp(1.3,5.6,Wind);
    const double Insects=C.Insects*Calm*(1.-Ramp(.01,.24,Rain))*(.43+.57*Moisture);
    const double Release=Water ? 0. : Sun*(1.-Ramp(.08,.36,Wet))*(1.-Ramp(.005,.16,Rain))*
        Ramp(.32,2.4,Wind+.85*Gust)*(1.-Ramp(7.,13.,Wind))*(.25+.75*C.Grass);
    return Weather{Shelter,Moisture,Sun,Insects,Release};
}

// Only rank already eligible dry feeding edges. A zero remains zero.
inline double Browse(const Community& C,const Ground& G)
{
    const double Green=Coast::Ramp(.15,.66,C.Grass+.27*C.Shrub);
    const double Light=Coast::Ramp(.08,.63,G.Sun);
    return std::clamp(.89+.22*Green*Light+.09*G.Regrowth-.09*G.Duff-.07*C.Flood,.8,1.2);
}
}
