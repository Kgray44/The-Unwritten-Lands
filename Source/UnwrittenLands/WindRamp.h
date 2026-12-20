#pragma once

#include <algorithm>

namespace Coast
{
// Displacement is measured before scaling into the cloud material's clock.
// Retain the part already travelled when the solo player changes the wind.
inline double CloudDistance(double velocity,double drift,double travel)
{
    return velocity*(drift*travel);
}

inline double CloudControl(double velocity,double drift,double travel,double offset,double length,double now)
{
    if (offset==0.) return velocity*(drift*length*travel/(now*6.32455532));
    return (CloudDistance(velocity,drift,travel)+offset)*(length/(now*6.32455532));
}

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
