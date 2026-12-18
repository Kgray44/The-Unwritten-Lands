#pragma once
#include "Mosaic.h"

// Artistic extinction for the native local fog volumes. No new weather,
// water, gameplay visibility decision or client-local oscillator.
namespace Mosaic
{
inline double Shelter(double level,double left,double right,double crowns)
{
    if (!std::isfinite(level+left+right+crowns) || std::min(left,right)<=-99.) return 0.;
    const double low=std::min(left,right)-level;
    const double high=std::max(left,right)-level;
    return Sat(.54*Ramp(.06,2.1,low)+.25*Ramp(.24,3.6,high)+.21*Sat(crowns));
}

struct FogResponse
{
    double Height,Radial;
};

inline FogResponse Valley(double shelter,double elevation,double light,double fog,
                          double wind,double front,double rain,double wet)
{
    if (!std::isfinite(shelter+elevation+light+fog+wind+front+rain+wet)) return {};
    // The two banks suppress ventilation. A passing wind front opens up a
    // thinner pocket without advecting a second independent weather field.
    const double cover=Sat(shelter);
    const double speed=std::max(wind,0.)*(1.-.32*cover)*(1.+.37*Sat(front));
    const double calm=1.-Ramp(.65,9.,speed);
    const double solar=Ramp(1.,22.,elevation)*Ramp(.5,8.,light);
    const double haze=Ramp(.002,.022,fog);
    const double pooled=calm*(.37+.63*cover)*(.58+.42*haze)*(1.-.93*solar)*
        (.84+.16*Sat(wet));
    const double shower=Sat(rain)*(.38+.62*haze);
    return {.72*pooled+.29*shower,.037*pooled+.086*shower};
}

// UE 5.9 measures height in unit radii and scales the UI falloff by .01.
// Keep the e-folding height near the creek, independent of sphere radius.
inline double Falloff(double radiusCm,double shelter)
{
    return std::clamp(radiusCm/(1.65+.85*Sat(shelter)),1.,5000.);
}
}
