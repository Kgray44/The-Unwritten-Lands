#pragma once
#include "Biosphere/Woodland.h"

namespace Verdant::Wildwood
{
// Decorative blades only. The floor, boot contacts and the persistent
// plant population do not depend on meadow streaming or the camera.
// An upper bound before the four habitat noises and the forest lookup.
// Tufts and water are at most one and flowers cannot exceed rooting cover.
// Round outward so a change in arithmetic contraction cannot drop a site.
inline double MaxGrass(double z,double grade)
{
    const double root=Coast::Ramp(1.36,4.8,z)*(1.-Coast::Ramp(.22,.64,grade));
    return 1.260001*root*(1.080001+.24*root);
}

// Shade and a continuous layer of fallen needles suppress tall coastal
// grass. Leave isolated trees, open meadow and broadleaf litter alone.
// Only shorten above the same buried heel, never enlarge a standing tuft.
inline double ForestBladeScale(const Biosphere::Woodland::Floor& floor,double height)
{
    using Coast::Ramp;
    const double cover=Ramp(.085,.405,floor.Needles)*Ramp(.12,.4,floor.Duff);
    const double shade=Ramp(.045,.45,floor.Shade);
    // Spare the low fringe. At full cover a 42 cm exposed stem tends
    // toward 16 cm, with variation retained across neighbouring plants.
    if (height<=.19) return 1.;
    const double surplus=height-.19;
    // Preserve height ordering even in the transition into full shade.
    return 1.-cover*shade*std::min(.62,.765*surplus/height);
}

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
    // Leave connected strips of full-height grass at the lit edge. Suppress
    // recruitment under needles and on the tread without thinning it twice.
    const double edge=Ramp(.19,.78,spread+.16*warp)*(1.-worn);
    const double density=(.65+.61*spread)*(1.-.59*dim)*(1.-.22*stress)*(1.-.72*worn);
    const double stature=(.72+.28*edge)*(1.-.31*dim)*(1.-.21*stress)*(1.-.7*worn);
    return {density,stature};
}
}
