#pragma once
#include "GroundGrass.h"

namespace Verdant::Wildwood
{
// A second chance on the SAME metre sites, for low grasses in the
// understory. Keep the open meadow, the worn tread and all stone rims.
// Density is in stands per square metre before physical fit and seating.
struct GladeGrass
{
    double Chance,Height;
};

inline GladeGrass GroundTuft(const Coast::Field& field,unsigned digest,double x,double y,
                             double z,double grade,double rock,double moisture,
                             const Biosphere::Woodland::Floor& ground)
{
    using Coast::Ramp;
    const bool corrie=digest==0x996ef6ceu,ridge=digest==0xcdc194a5u;
    const double soil=Ramp(1.45,4.9,z)*(1.-Ramp(.34,.65,grade))*(1.-Ramp(.46,.72,rock));
    const double path=Ramp(-3.,3.,x)*(1.-Ramp(54.,70.,x))*
        (1.-Ramp(.32,1.53,std::abs(y-.76*field.Noise(x,0.,12.,18414))));
    const double edge=Ramp(1.6,4.1,std::hypot(x,y))*(1.-.96*path);
    const double light=1.-Ramp(.54,.99,ground.Shade);
    const double damp=Ramp(.12,.56,moisture);
    const double patch=field.Noise(x,y,corrie ? 6.5 : ridge ? 3.2 : 4.8,digest^21309u);
    const double grain=field.Noise(x+patch,y-patch,1.63,digest^21107u);
    const double tuft=Ramp(-.49,.32,patch+.56*grain+.27*ground.Regrowth+.19*damp);
    const double region=corrie ? .63+.33*damp : ridge ? .44+.48*ground.Regrowth : .83;
    const double cover=soil*edge*region*(.17+.72*tuft)*(.67+.33*light)*(1.-.52*ground.Disturbance);
    return {cover,(.46+.34*light+.15*damp)*(.71+.27*tuft)};
}
}
