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
}
