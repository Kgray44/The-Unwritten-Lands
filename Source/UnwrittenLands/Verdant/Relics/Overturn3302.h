#pragma once
#include "BarkReach.h"

namespace Verdant::Relics::Bodies::Trial3302
{
// Arbor 6b9ae0b9. Do not alias the original Overturn, whose short
// twigs differ despite identical face counts. Local centimetres.
inline constexpr char MeshName[]="SM_Blowdown_OverturnFit";
inline constexpr std::array<Point,8> TipsCm={{
    {-41.72272,51.95965,104.74069},{-37.39925,33.11502,126.07634},
    {-40.14868,7.62895,126.00502},{-41.56238,-45.91463,108.40055},
    {-45.10234,-52.61888,101.03319},{-45.40561,-86.17052,96.12403},
    {-42.03265,-69.19859,72.44978},{-43.80288,-94.18652,56.80891}
}};
static_assert(OverturnBody.Count==56);
inline unsigned Tip(Point cm)
{
    if (cm.X> -37.) return 0;
    for (unsigned i=0;i<TipsCm.size();++i)
    {
        const auto v=Delta(cm,TipsCm[i]);
        if (Dot(v,v)<=.001*.001) return 1u<<i;
    }
    return 0;
}

// Each bit identifies one actual capsule expanded by 164 mm. A common
// bit at all three corners bounds every point by convexity. If no single
// primitive covers the triangle, try exactly one midpoint subdivision.
inline std::uint64_t Cover(Point p)
{
    std::uint64_t mask=0;
    unsigned i=0;
    for (const auto& c:OverturnBody.All())
    {
        const auto axis=Delta(c.B,c.A);
        const auto w=Delta(p,c.A);
        const double t=std::clamp(Dot(w,axis)/Dot(axis,axis),0.,1.);
        const auto v=Delta(p,Along(c.A,axis,t));
        const double limit=c.Radius+.164;
        if (Dot(v,v)<limit*limit) mask|=std::uint64_t(1)<<i;
        ++i;
    }
    return mask;
}
inline bool Split(Point a,Point b,Point c,std::uint64_t x,std::uint64_t y,std::uint64_t z)
{
    const auto mid=[](Point u,Point v){return Cover(Along(u,Delta(v,u),.5));};
    const auto ab=mid(a,b),bc=mid(b,c),ca=mid(c,a);
    return (x&ab&ca) && (y&ab&bc) && (z&bc&ca) && (ab&bc&ca);
}
}
