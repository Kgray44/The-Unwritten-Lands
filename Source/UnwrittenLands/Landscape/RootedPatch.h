#pragma once
#include "Mosaic.h"

namespace Mosaic
{
// Metres. Fit a plane to the actual floor on opposite sides of the clump.
// A seam can also cross the sides perpendicular to the stem's bearing.
// Keep the root pad below the fitted surface without burying small leaves.
struct PlantSeat
{
    double East=0.,North=0.,Down=0.;
    explicit operator bool() const { return Down>0.; }
};

template<class Height>
inline PlantSeat Seat(double x,double y,double h,double radius,double grade,
                      double rootDepth,bool flat,const Height& floor)
{
    if (!(radius>0. && rootDepth>0. && h>0. && grade>0.) ||
        !std::isfinite(radius+rootDepth+h+grade)) return {};
    const double e=floor(x+radius,y)-h,w=floor(x-radius,y)-h;
    const double n=floor(x,y+radius)-h,s=floor(x,y-radius)-h;
    if (!std::isfinite(e+w+n+s)) return {};
    const double a=(e-w)*.5/radius,b=(n-s)*.5/radius;
    if (!(a*a+b*b<=grade*grade)) return {};
    double low=std::min({0.,.5*(e+w),.5*(n+s)});
    double high=std::max({0.,.5*(e+w),.5*(n+s)});
    for (int i:{-1,1})
    for (int j:{-1,1})
    {
        const double u=radius*i,v=radius*j;
        const double d=floor(x+u,y+v)-h-a*u-b*v;
        if (!std::isfinite(d)) return {};
        low=std::min(low,d);
        high=std::max(high,d);
    }
    // All original flowering stems and meadow clumps start below the
    // pivot. Use only a fraction of that burial for ground variation.
    const double sink=std::max(flat ? .002 : .004,.004-low-.54*rootDepth);
    if (sink>(flat ? .007 : .017) || high+sink>(flat ? .012 : .044)) return {};
    return {a,b,sink};
}

// The original track budget includes 32 far samples beginning at
// 168.96 m. Where those already miss dry ground, put the same attempts
// into the low vegetation around the graded clearing. No camera input.
struct TurfCenter
{
    double X,Y,H;
    bool Clearing;
};

template<class Height>
inline TurfCenter TurfSite(U32 seed,int cell,const Height& floor)
{
    const double u=Unit(seed,cell,0,990),v=Unit(seed,cell,0,991);
    const double x=(cell+u)*.48,y=(v-.5)*4.5;
    const double h=floor(x,y);
    if (cell<352 || cell>=384 || !(h<1.25)) return {x,y,h,false};
    const double angle=.46+(cell-352+u)*((6.283185307179586-.92)/32.);
    const double radius=std::sqrt(Mix(1.65*1.65,5.2*5.2,v));
    const double a=radius*std::cos(angle),b=radius*std::sin(angle);
    return {a,b,floor(a,b),true};
}

inline bool TurfClear(const TurfCenter& site,double u,double v)
{
    return u*u+v*v>=1.8 && (!site.Clearing || u<=0. || std::abs(v)>=2.72);
}

// Use a peripheral site in an existing patch for smaller neighbours.
// No additional instances. Keep river, shore and timber colonies intact.
inline Herb Margin(Herb main,const Patch& patch,double shade,double roll)
{
    if (main==Herb::Fern || main==Herb::Bilberry || main==Herb::Sapling)
    {
        if (patch.Water>.59 && shade>.46) return roll<.67 ? Herb::Moss : Herb::Fungi;
        return shade>.38 ? Herb::Litter : Herb::Sorrel;
    }
    if (main==Herb::Oat || main==Herb::Yarrow || main==Herb::Fireweed)
        return (patch.Water>.49 && roll<.70) ? Herb::Sorrel : Herb::Fescue;
    return main;
}
}
