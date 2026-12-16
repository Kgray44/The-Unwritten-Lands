#pragma once

#include <algorithm>

namespace Coast
{
// Integral of smoothstep with clamped endpoints. A phase driven by an
// absolute clock must integrate wind velocity, including after a reversal.
inline double SmoothIntegral(double u)
{
    if (u<=0.) return 0.;
    if (u>=1.) return u-.5;
    return u*u*u*(1.-.5*u);
}

// Seconds of equivalent full wind since the last front command.
inline double WindExposure(double elapsed,double start,bool rising,double span)
{
    span=std::max(span,1.);
    const double sign=rising ? 1. : -1.;
    const double end=start+sign*std::max(elapsed,0.)/span;
    return sign*span*(SmoothIntegral(end)-SmoothIntegral(start));
}
}
