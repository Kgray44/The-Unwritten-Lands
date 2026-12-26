#pragma once
#include "ForestArt.h"
namespace WildwoodStudio::HanamiWoodlandMap {
// An authored, separate population-map experiment. Values are engineering
// geography/ecology targets, NOT measured canopy cover or a species survey.
// Actual sampled dry support/grade/moisture and later native root fit remain
// the authority. Old named field and flowering cores retain their map values.
inline constexpr std::uint64_t RevisionSalt=UINT64_C(0x574f4f444c414e32);
// Same new candidate root lottery across map refinements; fingerprint changes.
inline constexpr std::uint64_t PopulationSeedSalt=UINT64_C(0x574f4f444c414e31);
inline double Curve(double A,double B,double V){const double T=std::clamp((V-A)/(B-A),0.,1.);return T*T*(3.-2.*T);}
inline double Lerp(double A,double B,double W){return A+(B-A)*W;}
inline double Strength(const ForestArt::Site& Raw,double Meadow,double Cherry,double Broad,double Gap){
 if(!Raw.Valid||Raw.Wet||Raw.Channel||Raw.WaterDepthM<0.||Raw.WaterDepthM>.001||Raw.NormalZ<=0.||Raw.Slope<0.||Raw.Slope>=.56||Raw.DrainageDistanceM<=1.9||Raw.RockPotential>=.64||Raw.Moisture<=.20||Raw.Moisture>=.98||Raw.Exposure>=.90||!std::isfinite(Meadow+Cherry+Broad+Gap+Raw.CanopyPotential+Raw.Slope+Raw.Moisture+Raw.Exposure+Raw.RockPotential+Raw.DrainageDistanceM))return 0.;
 // Physical opportunity is not actual canopy. A continuous broad stand mask
 // selects supported wooded shoulders; fine spatial openings remain explicit.
 const double P=std::min({Curve(.32,.72,Raw.CanopyPotential),Curve(.20,.43,Raw.Moisture),1.-Curve(.88,.98,Raw.Moisture),1.-Curve(.34,.56,Raw.Slope),1.-Curve(.36,.64,Raw.RockPotential),Curve(1.9,5.5,Raw.DrainageDistanceM),1.-Curve(.58,.90,Raw.Exposure)});
 const double Protected=(1.-Curve(.015,.18,Meadow))*(1.-Curve(.10,.42,Cherry));
 // First exact whole-map trial: original stand footprint seed31 passed
 // 93->241 sites; seed32 125->228 was below the unchanged 2x target.
 // Broaden the ordinary contiguous stand's low-frequency shoulder, not
 // physical admission, named protection, or actual fine glade frequency.
 const double Stand=Curve(.14,.47,Broad),Glade=1.-.90*Curve(.73,.95,Gap);
 return std::clamp(P*Protected*Stand*Glade,0.,1.);
}
inline ForestArt::Site Respond(const ForestArt::Site& Old,const ForestArt::Site& Raw,double Meadow,double Cherry,double Broad,double Gap,double Succession){
 auto Out=Old;if(!Old.Biome.Active||!Old.Valid||!std::isfinite(Succession)||Old.Biome.SignatureDistrictInterior>.42||Old.Biome.SignatureGroveIntent>.35||Old.Biome.SignatureCore>.18||Old.Biome.YoshinoShare>.26)return Out;
 const double Weight=Strength(Raw,Meadow,Cherry,Broad,Gap);if(Weight<=0.)return Out;
 auto& B=Out.Biome;B.WoodlandMapStrength=Weight;
 // New ordinary wooded stand ecology: sheltered moist aspen transition and
 // conifer-dominant mature cohorts. Unbound hardwood/wetwood remain explicitly
 // unbound; no substitution of Aspen for prior hardwood or water topology.
 const double Mature=Curve(.20,.78,Succession),Pioneer=.25+.15*(1.-Mature)+.06*Curve(.45,.78,Raw.Moisture);
 const double Wetwood=.04+.08*Curve(.70,.94,Raw.Moisture),Hardwood=.12+.06*Curve(.42,.76,Raw.Moisture);
 const double Conifer=1.-Pioneer-Wetwood-Hardwood;
 // Only the named new habitat blend changes the map targets. Preserve the
 // original admitted signature absolute share (within existing hardwood).
 const double TargetHardwood=std::max(Hardwood,B.YoshinoShare),TargetConifer=Conifer-(TargetHardwood-Hardwood);
 B.Conifer=Lerp(B.Conifer,TargetConifer,Weight);B.Pioneer=Lerp(B.Pioneer,Pioneer,Weight);B.Wetwood=Lerp(B.Wetwood,Wetwood,Weight);B.Hardwood=Lerp(B.Hardwood,TargetHardwood,Weight);
 B.Density=Lerp(B.Density,.81+.15*Mature,Weight);B.Closure=Lerp(B.Closure,.72+.20*Mature,Weight);B.Age=Lerp(B.Age,.46+.48*Mature,Weight);
 // Floor TARGETS follow the authored stand structure and distinct physical
 // niches; actual ForestArt canopy halo/light remains the final ground owner.
 const double Moist=Curve(.30,.73,Raw.Moisture),Soil=1.-Curve(.28,.64,Raw.RockPotential),Shade=std::clamp(B.Closure,0.,1.);
 B.Grass=Lerp(B.Grass,(.10+.50*(1.-Shade))*Soil,Weight);B.Fern=Lerp(B.Fern,(.38+.52*Moist)*Soil,Weight);B.Shrub=Lerp(B.Shrub,(.44+.34*Moist)*(1.-.28*Shade)*Soil,Weight);
 B.Moss=Lerp(B.Moss,(.30+.55*Moist)*Soil,Weight);B.Litter=Lerp(B.Litter,(.65+.25*Mature)*Soil,Weight);B.Deadwood=Lerp(B.Deadwood,(.32+.42*Mature)*Soil,Weight);if(B.Flower>=0.)B.Flower=Lerp(B.Flower,(.15+.37*(1.-Shade))*Soil,Weight);
 Out.CanopyPotential=std::clamp(B.Closure*(B.Conifer+B.Pioneer+B.YoshinoShare),0.,1.);Out.FernPotential=B.Fern;return Out;
}
}
