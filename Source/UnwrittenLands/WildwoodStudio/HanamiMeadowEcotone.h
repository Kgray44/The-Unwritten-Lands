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
inline constexpr double MinimumOpportunity=.075;
inline double CellRank(double Sum,double Best,unsigned Eligible,double Roll){
    if(!Eligible||!std::isfinite(Sum+Best+Roll))return 0.;
    return .65*Sum/16.+.30*Best+.05*std::clamp(Roll,0.,1.);
}
}
