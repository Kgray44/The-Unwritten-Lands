#pragma once
#include "HanamiTerrainSubstrate.h"
namespace WildwoodStudio::HanamiArtOpenSubstrate {
// Material opportunity only. This does not change rock/soil physical contacts,
// canopy placement, rooted grass quotas, hydrology or collision.
inline double Meadow(const HanamiTerrainSubstrate::Site& S){
 if(!S.Dry||!S.Mapped||!HanamiTerrainSubstrate::Evaluate(S).Valid)return 0.;
 // Rooted meadow remains stricter; source PBR can represent continuous low
 // cover on moderately sloping soil, including real dry channel shoulders.
 const double Soil=(1.-HanamiTerrainSubstrate::Smooth(.38,.72,S.Rock))*HanamiTerrainSubstrate::Smooth(.74,.92,S.NormalZ)*(1.-HanamiTerrainSubstrate::Smooth(.43,.85,S.Slope));
 const double Light=1.-HanamiTerrainSubstrate::Smooth(.28,.62,S.Canopy);
 const double Moist=HanamiTerrainSubstrate::Smooth(.13,.31,S.Moisture);
 const double Drain=HanamiTerrainSubstrate::Smooth(.20,1.40,S.DrainageM);
 const double Prior=HanamiTerrainSubstrate::Smooth(.10,.44,S.Grass);
 return std::clamp(Soil*Light*Moist*Drain*Prior,0.,1.);
}

// Density and closure are both mapped proposals. Neither constitutes observed
// branch silhouette; this only reconciles the material prior with stock intent.
struct Cover {bool Valid=false;double Canopy=0.,Meadow=0.,Woodland=0.;};
inline Cover Coherent(const HanamiTerrainSubstrate::Site& S,double Density,double Closure){

 const auto Prior=HanamiTerrainSubstrate::Evaluate(S);
 if(!Prior.Valid||!std::isfinite(Density)||!std::isfinite(Closure)||Density<0.||Density>1.||Closure<0.||Closure>1.)return {};
 if(!S.Dry||!S.Mapped)return {true,S.Canopy,0.,0.};
 const double Occupancy=.25+.75*HanamiTerrainSubstrate::Smooth(.10,.68,Density);
 const double Canopy=std::clamp(std::min(S.Canopy,Closure)*Occupancy,0.,1.);
 HanamiTerrainSubstrate::Site Q=S;Q.Canopy=Canopy;const auto Aligned=HanamiTerrainSubstrate::Evaluate(Q);
 // Dry, rootable-retaining soil only, not a force-green cliff, wet surface,
 // generic desert, or unmapped biome. Restore old eligible coverage only
 // inside this conservative physical envelope; no root admission changes.
 const double Soil=(1.-HanamiTerrainSubstrate::Smooth(.44,.72,S.Rock))*HanamiTerrainSubstrate::Smooth(.74,.92,S.NormalZ)*(1.-HanamiTerrainSubstrate::Smooth(.45,.85,S.Slope));
 const double Open=1.-HanamiTerrainSubstrate::Smooth(.25,.68,Canopy);
 const double Moist=HanamiTerrainSubstrate::Smooth(.09,.28,S.Moisture),Drain=HanamiTerrainSubstrate::Smooth(.20,1.40,S.DrainageM);
 const double Grass=HanamiTerrainSubstrate::Smooth(.08,.42,S.Grass);
 const double Candidate=Soil*Open*Moist*Drain*std::max(Grass,.78*Open*HanamiTerrainSubstrate::Smooth(.06,.25,S.Grass));
 const double Existing=Meadow(S);
 const double SafeOld=std::max(Prior.Meadow,Aligned.Meadow)*HanamiTerrainSubstrate::Smooth(.06,.25,S.Grass)*(1.-HanamiTerrainSubstrate::Smooth(.60,.72,S.Rock))*HanamiTerrainSubstrate::Smooth(.74,.84,S.NormalZ)*(1.-HanamiTerrainSubstrate::Smooth(.65,.85,S.Slope));
 return {true,Canopy,std::clamp(std::max({Existing,Candidate,SafeOld}),0.,1.),Aligned.Woodland};
}

// Surface material extent, not rooted vegetation admission. All independent
// physical eligibility gates still apply; the most restrictive factor bounds
// coverage. Multiplying six correlated confidences suppressed viable meadow
// transitions even after the material's own verified role correction.
inline Cover ContinuousMeadow(const HanamiTerrainSubstrate::Site& S,double Density,double Closure){
 const auto Base=Coherent(S,Density,Closure);
 if(!Base.Valid||!S.Dry||!S.Mapped)return Base;
 using HanamiTerrainSubstrate::Smooth;
 // Use the exact existing Coherent confidence domains, not tighter
 // unvalidated substitutes. Their conjunction is bounded by the weakest
 // independent condition; repeated slope/normal/rock measures do not multiply.
 const double Soil=std::min({1.-Smooth(.44,.72,S.Rock),Smooth(.74,.92,S.NormalZ),1.-Smooth(.45,.85,S.Slope)});
 const double Open=1.-Smooth(.25,.68,Base.Canopy);
 const double Moist=Smooth(.09,.28,S.Moisture),Drain=Smooth(.20,1.40,S.DrainageM);
 const double Grass=std::max(Smooth(.08,.42,S.Grass),.78*Open*Smooth(.06,.25,S.Grass));
 // No expansion in the retained shaded woodland. Fade the additional
 // opportunity continuously to the exact old value at the .57 shade gate.
 const double ShadeRetention=1.-Smooth(.47,.57,Base.Canopy);
 const double Opportunity=std::min({Soil,Open,Moist,Drain,Grass});
 const double Candidate=Base.Meadow+ShadeRetention*std::max(0.,Opportunity-Base.Meadow);
 return {true,Base.Canopy,std::max(Base.Meadow,std::clamp(Candidate,0.,1.)),Base.Woodland};
}
// Refine only the material opportunity inside a fully signed dry/mapped
// source-grid quad. The actual adaptive terrain vertex supplies local
// normal/rock/moisture/drainage; interpolated authored grass and aligned
// canopy remain the ecological owner. This is not physical grass stock.
inline double VertexMeadow(double Prior,bool SignedMappedQuad,const HanamiTerrainSubstrate::Site& V){
 if(!SignedMappedQuad||!V.Dry||!V.Mapped||!HanamiTerrainSubstrate::Evaluate(V).Valid||
    !std::isfinite(Prior)||Prior<0.||Prior>1.||V.NormalZ<=.74||V.Rock>=.72||V.Slope>=.85||V.Canopy>=.57)return Prior;
 using HanamiTerrainSubstrate::Smooth;
 const double Soil=std::min({1.-Smooth(.44,.72,V.Rock),Smooth(.74,.92,V.NormalZ),1.-Smooth(.45,.85,V.Slope)});
 const double Open=1.-Smooth(.25,.68,V.Canopy);
 const double Moist=Smooth(.09,.28,V.Moisture),Drain=Smooth(.20,1.40,V.DrainageM);
 const double Grass=std::max(Smooth(.08,.42,V.Grass),.78*Open*Smooth(.06,.25,V.Grass));
 const double Retention=1.-Smooth(.47,.57,V.Canopy);
 const double Opportunity=std::min({Soil,Open,Moist,Drain,Grass});
 return std::clamp(Prior+Retention*std::max(0.,Opportunity-Prior),0.,1.);
}

}
