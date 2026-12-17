#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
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
