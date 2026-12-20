#pragma once
#include "WetWood.h"

// Cosmetic contact between the visible lower planks and the sampled
// free surface. All distances in this file are in centimetres. The
// section does not infer a surface through missing or dry neighbours.
namespace Driftwood::Waterline
{
namespace Wet=WetWood;
constexpr int Lanes=4, Corners=Lanes*2;
constexpr int Vertices=2*Wet::Runs*Corners;
struct Crossing
{
    int lower=-1;
    double fraction=0.,fade=0.;
    bool valid() const { return lower>=0; }
};
inline Crossing cross(const double (&depth)[Wet::Stride])
{
    // When heeled, the first few planks can slope down toward the outside.
    // Take the outer rising crossing. Suppress the seam when the upper
    // limit of the dynamic mesh is under water, or only the tip touches.
    double deepest=0.;
    Crossing result;
    for (int i=1;i<Wet::Stride;++i)
    {
        const double a=depth[i-1], b=depth[i];
        deepest=std::max(deepest,a);
        if (a>0. && b<=0.) result={i-1,a/(a-b),0.};
    }
    if (!result.valid() || depth[Wet::Courses]>=0.) return {};
    result.fade=std::clamp(std::min(deepest,-depth[Wet::Courses])/2.,0.,1.);
    return result;
}

// Dampen the join in the first few millimetres. Spread out the reflected
// sky on the outer shoulder only while the surface climbs over dry wood.
struct Stripe
{
    double offset,lift,r,g,b,opacity;
};
// Small reflections run along each side independently. Shared span ends
// use the same station, surface height and instant, keeping the join closed.
inline double glint(int station,int side,double height,double seconds)
{
    const double a=.71*station+2.3*side+.12*height;
    return std::clamp(.45+.33*std::sin(a-seconds*2.1)+.26*std::sin(2.37*a+seconds*1.4),0.,1.);
}
inline Stripe tint(int lane,double fresh,double day,double glimmer=1.)
{
    const double energy=std::clamp(fresh,0.,1.);
    const double light=std::clamp(day,0.,1.);
    const double gleam=.08+.92*glimmer;
    switch (lane)
    {
    case 0: return {-.55,.45,.008,.024,.021,.31};
    case 1: return {.95,.32,.018,.042,.041,.29};
    case 2: return {1.70+gleam*(.91+1.87*energy),.34+gleam*(.21+energy),.42*light,.54*light,
                    .58*light,(.23+.25*energy)*light*gleam};
    default:return {3.3+gleam*(1.9+5.1*energy),.1,0.,0.,0.,0.};
    }
}
}
