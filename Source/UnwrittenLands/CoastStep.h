#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
inline double Immersion(double depth)
{
    const double t=std::clamp((depth-35.)/25.,0.,1.);
    return t*t*(3.-2.*t);
}

// Divide one existing burst across a stride. Each time slice has a pair
// of left/right releases with independent jitter. Keep landings immediate.
inline double BowDelay(int index,int count,double jitter,double original,double weight)
{
    const int pairs=(count+1)/2;
    if (!pairs || weight<=0.) return original;
    const double release=.155*(index/2+jitter)/pairs;
    return original+(release-original)*weight;
}

// Height change on the contact tangent, carried with the local water.
// dx,dy are the walker's displacement, not its speed or facing.
inline double BowRise(double dx,double dy,double seconds,double vx,double vy,double vz,
                      double nx,double ny,double nz)
{
    const double rise=vz*seconds-(nx*(dx-vx*seconds)+ny*(dy-vy*seconds))/std::max(.5,nz);
    return std::clamp(rise,-25.,25.);
}

// Signed heights above a local wave tangent. Join the leg to the trunk
// over the last 15 cm of thigh so alternating legs converge at the waist.
struct WaterlineWeights
{
    double ankle,knee,hip,pelvis,chest;
};

inline WaterlineWeights Waterline(double ankle,double knee,double hip,double pelvis,double chest)
{
    auto along=[](double lower,double upper)
    {
        if (lower>=0.) return 0.;
        if (upper<=0.) return 1.;
        return -lower/(upper-lower);
    };
    const double shin=along(ankle,knee);
    const double thigh=along(knee,hip);
    const double torso=along(pelvis,chest);
    const double t=std::clamp(1.-hip/15.,0.,1.);
    const double body=t*t*(3.-2.*t);
    return {(1.-shin)*(1.-body),shin*(1.-thigh)*(1.-body),shin*thigh*(1.-body),
            body*(1.-torso),body*torso};
}

// Cosmetic only. Use the same cm and seconds as the water query and
// character velocity. Keep the existing 52-drop maximum per footstep.
struct StepSpray
{
    double Gain, CarryX, CarryY;
    int Count;
};

inline StepSpray CreekStep(double vx,double vy,double ux,double uy,double depth)
{
    if (!(depth>0.)) return {};
    // A foot can displace a thin film, but it cannot lift a full plume
    // out of it. Above ankle depth the displaced volume saturates.
    const double fill=std::clamp(depth/18.,0.,1.);
    const double volume=fill*fill*(3.-2.*fill);
    const double pace=std::hypot(vx,vy);
    const double relative=std::hypot(vx-ux,vy-uy);
    // Keep a vertical foot strike at low speed. Apply the current after
    // that floor, so the first step still responds to opposing water.
    const double strike=std::max(.45,pace*.002);
    const double kick=std::clamp(strike+.00132*(relative-pace),.23,1.38);
    const double gain=kick*(.58+.42*volume);
    const double carry=std::min(.62,135./std::max(1.,std::hypot(ux,uy)));
    return {gain,carry*ux,carry*uy,int(38.*gain*(.22+.78*volume))};
}

inline StepSpray WaterStrike(double vx,double vy,double fall,double ux,double uy,double depth)
{
    auto splash=CreekStep(vx,vy,ux,uy,depth);
    if (depth>0. && fall>140.)
    {
        const double impulse=std::clamp((fall-140.)/430.,0.,1.)*std::clamp(depth/12.,0.,1.);
        splash.Gain=std::min(1.55,splash.Gain+impulse);
        splash.Count=std::min(52,splash.Count+int(36.*impulse));
    }
    return splash;
}

// Solve height with the same linear drag and gravity as Spindrift.
// Estimate first re-entry at a locally translating tangent plane.
inline double Reentry(double lift,double height=3.)
{
    constexpr double drag=1.45,terminal=980./drag;
    double t=std::clamp((lift+std::sqrt(lift*lift+1960.*height))/980.,.01,1.);
    for (int i=0;i<3;++i)
    {
        const double v=(lift+terminal)*std::exp(-drag*t);
        const double z=height+(lift+terminal-v)/drag-terminal*t;
        t=std::clamp(t+z/std::max(1.,terminal-v),.01,1.);
    }
    return t;
}
}
