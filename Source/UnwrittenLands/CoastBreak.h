#pragma once

#include "CoastPlume.h"

namespace Coast
{
// Metres and seconds, in the same world frame as Plume::Jet. Use the
// rising part of the incoming breaker and leave the dark channel clear.
inline double BreakLift(const Plume& out,double x,double y,double depth,double height,double upward)
{
    if (!(out.Rate>0. && depth>.08 && depth<1.6 && height>-.02 && upward>.065)) return 0.;
    const double j=out.Jet(x,y);
    const double seam=4.*j*(1.-j);
    const double lift=Ramp(.065,.48,upward)*Ramp(-.02,.12,height);
    return Ramp(.4,.95,seam)*lift*Ramp(.08,.21,depth)*(1.-Ramp(1.,1.6,depth));
}
}
