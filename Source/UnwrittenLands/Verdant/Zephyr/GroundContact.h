#pragma once
#include <algorithm>
#include <cmath>
namespace Verdant::Zephyr::GroundContact
{
inline constexpr int MaxMoving=8, MaxPerPlant=2;
struct Motion {double Distance{},Height{},Duration{},Turn{}; bool Brittle{};};
inline Motion Plan(unsigned code,double speed,double landing,double wet,double rain,double depth,double variation)
{
    if (code<401 || code>410 || !std::isfinite(speed) || !std::isfinite(landing) ||
        !std::isfinite(wet) || !std::isfinite(rain) || !std::isfinite(depth) ||
        !(variation>=0. && variation<=1.) || depth>0. || (speed<65. && landing<140.)) return {};
    const bool twig=code==407 || code==408;
    const double load=std::clamp((speed+landing*.35)/650.,0.,1.);
    const double damp=std::clamp(std::max(wet,rain),0.,1.);
    const double loose=1.-.78*damp;
    return {(twig ? 7.:18.)*(.30+.70*load)*loose,
        (twig ? 2.:11.)*(.35+.65*load)*loose,
        .24+.35*load, (twig ? .24:1.75)*(load+.25)*loose*(variation<.5 ? -1.:1.),
        twig && damp<.22 && load>.44};
}
// Natural-scale loose blossom, separate from leaf/twig fracture. The
// existing actual sole, weather wetness and rain own admission. These bounded
// visual motion coefficients are a private spring trial, not a calibrated
// particle or hydrodynamic model. Wet petals adhere; water is held here.
inline Motion PetalPlan(double speed,double landing,double wet,double rain,double depth,double variation)
{
    if(!std::isfinite(speed)||!std::isfinite(landing)||!std::isfinite(wet)||!std::isfinite(rain)||
       !std::isfinite(depth)||!std::isfinite(variation)||speed<0.||landing<0.||wet<0.||wet>1.||
       rain<0.||rain>1.||depth!=0.||variation<0.||variation>1.||
       (speed<65.&&landing<140.)||std::max(wet,rain)>.45)return {};
    const double load=std::clamp((speed+landing*.35)/650.,0.,1.);
    const double dry=1.-std::max(wet,rain);
    return {(5.+17.*load)*dry,(1.+4.*load)*dry,.20+.28*load,
        (variation<.5?-1.:1.)*(.30+1.15*load)*dry,false};
}
// Rooted plants flex under the sole then recover fully at the same heel.
// These are visual deformation controls, not a new vegetation physics solver.
inline Motion RootedPlan(double speed,double landing,double wet,double rain,double depth)
{
    if (!std::isfinite(speed) || !std::isfinite(landing) || !std::isfinite(wet) ||
        !std::isfinite(rain) || !std::isfinite(depth) || depth>0. || (speed<65. && landing<140.)) return {};
    const double load=std::clamp((speed+landing*.35)/650.,0.,1.);
    const double damp=std::clamp(std::max(wet,rain),0.,1.);
    return {0.,0.,.52+.32*load+.18*damp,(.14+.27*load)*(1.-.23*damp),false};
}
inline double Bend(double t)
{
    t=std::clamp(t,0.,1.);
    const double s=t<.24 ? t/.24 : (1.-t)/.76;
    return s*s*(3.-2.*s);
}
inline double Ease(double t) {t=std::clamp(t,0.,1.);return 1.-(1.-t)*(1.-t);}
inline double Arc(double t) {t=std::clamp(t,0.,1.);return 4.*t*(1.-t);}
}
