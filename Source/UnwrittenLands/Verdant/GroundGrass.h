#pragma once
#include "Biosphere/Woodland.h"

namespace Verdant::Wildwood
{
// Decorative blades only. The floor, boot contacts and the persistent
// plant population do not depend on meadow streaming or the camera.
struct GrassSite
{
    double Density, Stature;
};

inline GrassSite Swale(const Coast::Field& f,double x,double y,
                       const Biosphere::Woodland::Floor& ground)
{
    using Coast::Ramp;
    // A loose path with two soft ends. Keep short tufts between worn
    // pockets. Outside it the same slope can carry open and shaded grass.
    const double reach=Ramp(-5.,5.,x)*(1.-Ramp(52.,72.,x));
    const double axis=1.65*f.Noise(x,0.,12.,18414)+.44*f.Noise(x,0.,4.3,18415);
    const double warp=f.Noise(x,y,4.6,18416);
    const double swath=f.Noise(x-.87*warp,y+1.38*warp,2.7,18417);
    const double path=reach*(1.-Ramp(.22,1.66+.51*warp,std::abs(y-axis)));
    const double worn=std::max(path,1.-Ramp(.35,2.9,std::hypot(x,y)));
    const double spread=Ramp(-.69,.48,swath+.34*warp+.32*ground.Regrowth);
    const double dim=std::clamp(.59*ground.Shade+.67*ground.Needles+.22*ground.Leaves,0.,1.);
    const double stress=std::clamp(.78*ground.Disturbance+.37*ground.Drainage,0.,1.);
    const double density=(.44+.82*spread)*(1.-.78*dim)*(1.-.38*stress)*(1.-.69*worn);
    const double stature=(.53+.47*spread)*(1.-.43*dim)*(1.-.36*stress)*(1.-.72*worn);
    return {density,stature};
}
}
