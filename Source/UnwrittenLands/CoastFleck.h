#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
// Expected groups per second per immersed leg. Slip is in m/s.
inline double SheddingRate(double slip,double weight,double density)
{
    const double run=std::clamp((slip-.08)/.85,0.,1.);
    return run*(2.-run)*std::clamp(weight,0.,1.)*std::clamp(density,0.,1.)*9.;
}

// Surface tracers only. Apply a cylinder's local disturbance in the moving
// leg frame, then return to world velocity. All lengths in cm, time in s.
inline bool SkirtLeg(double x,double y,double radius,double slipX,double slipY,
                     double weight,double& vx,double& vy)
{
    if (weight<=0. || radius<=0.) return true;
    const double rr=x*x+y*y,r2=radius*radius;
    if (rr>=25.*r2) return true;
    if (rr<r2) return false;
    const double fade=std::min(1.,(25.-rr/r2)/16.);
    const double gain=weight*fade*r2/rr;
    const double twiceNormal=2.*(x*slipX+y*slipY)/rr;
    vx+=gain*(slipX-x*twiceNormal);
    vy+=gain*(slipY-y*twiceNormal);
    return true;
}
}
