#pragma once
#include "HanamiMeadowV9.h"
namespace WildwoodStudio::HanamiMeadowEcotone
{
// Existing native grass source envelope remains a proxy. This is a continuous
// habitat opportunity, not extra plant mass, optics, or a second population owner.
inline constexpr double ParentReachM=4.5;
template<class Site> double Opportunity(const Site& H,double Light,double Field){
    using Ecology::GroundCurve;
    if(!HanamiSpringHabitat::Meadow(H,Light)||H.RockPotential>=.56||!std::isfinite(Field+H.Exposure+H.Moisture+H.Slope+H.NormalZ+H.DrainageDistanceM)||H.Moisture>.95||H.Exposure<.30)return 0.;
    const double Open=GroundCurve(.62,.91,Light),Sun=GroundCurve(.30,.75,H.Exposure);
    const double Moist=GroundCurve(.22,.48,H.Moisture)*(1.-GroundCurve(.84,.95,H.Moisture));
    const double Ground=(1.-.8*GroundCurve(.30,.56,H.RockPotential))*(1.-.7*GroundCurve(.25,.40,H.Slope));
    // In actual lit suitable field cores, continuous coherent swards do not
    // rely on a certain noise threshold. Dappled margins remain irregular.
    const double Colony=GroundCurve(.22,.78,Field);
    return Ground*Moist*(.18+.82*Open)*(.24+.76*Sun)*(.20+.80*Colony);
}

// Add only to a previously unfilled micro-patch, never replace viable V9
// roots. Existing physical dry/meadow rules remain authoritative. Broad
// open sun and actual crown light are separate from moisture: a dry-rooted
// humid meadow is not automatically unsuitable. Noise ranks colony edges.
inline constexpr unsigned AdditivePatchCap=3,AdditiveRootCap=192;
inline constexpr double OpenMinimumLight=.78,OpenMinimumExposure=.48,OpenMinimumOpportunity=.25;
template<class Site> double OpenOpportunity(const Site& H,double Light,double Field){
    using Ecology::GroundCurve;
    if(!HanamiSpringHabitat::Meadow(H,Light)||!std::isfinite(Field+H.Exposure+H.Moisture+H.Slope+H.NormalZ+H.DrainageDistanceM+H.RockPotential)||
       H.RockPotential>=.56||Light<OpenMinimumLight||H.Exposure<OpenMinimumExposure)return 0.;
    const double Sun=GroundCurve(OpenMinimumExposure,.82,H.Exposure),Open=GroundCurve(OpenMinimumLight,.96,Light);
    const double Moisture=.65+.35*GroundCurve(.22,.55,H.Moisture);
    const double Ground=(1.-.55*GroundCurve(.30,.56,H.RockPotential))*(1.-.45*GroundCurve(.25,.40,H.Slope));
    const double Colony=GroundCurve(.20,.80,Field);
    return Ground*Moisture*(.55+.45*Open)*(.65+.35*Sun)*(.75+.25*Colony);
}
inline constexpr double MinimumOpportunity=.075;
inline double CellRank(double Sum,double Best,unsigned Eligible,double Roll){
    if(!Eligible||!std::isfinite(Sum+Best+Roll))return 0.;
    return .65*Sum/16.+.30*Best+.05*std::clamp(Roll,0.,1.);
}
}
