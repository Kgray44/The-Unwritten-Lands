#pragma once
#include <algorithm>
#include <cmath>
namespace Atmosphere {
// Existing wind voice is a cosmetic output, never a physical gust source.
// In flight use already solved airspeed; choose the larger contribution, so
// environmental wind and airframe wind cannot be added as duplicate energy.
inline double FlightWindVoice(double ambient,double airspeed,bool flying){
    if(!std::isfinite(ambient))return 0.;ambient=std::clamp(ambient,0.,1.);
    if(!flying||!std::isfinite(airspeed)||airspeed<0.)return ambient;
    const double x=std::clamp((airspeed-3.)/23.,0.,1.);
    return std::max(ambient,.65*x*x*(3.-2.*x));
}
}
