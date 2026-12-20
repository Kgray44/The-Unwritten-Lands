#pragma once
#include "Bodies.h"

namespace Verdant::Relics::Bodies
{
// Same strict bark-to-solid vertex limit as CheckBodies.py. A single
// failed point vetoes the form. This cannot certify the reverse bound,
// apertures, provenance, triangle interiors or an installed contact.
inline bool WithinReach(const Layout& body,Point p)
{
    if (!body.Count || body.Count>body.Segments.size() ||
        !(std::abs(p.X)<10. && std::abs(p.Y)<10. && std::abs(p.Z)<10.)) return false;
    for (const auto& c:body.All())
    {
        const auto axis=Delta(c.B,c.A);
        const double square=Dot(axis,axis);
        if (!(square>0. && c.Radius>0.)) return false;
        const double t=std::clamp(Dot(Delta(p,c.A),axis)/square,0.,1.);
        const auto e=Delta(p,Along(c.A,axis,t));
        const double limit=c.Radius+.165;
        if (Dot(e,e)<limit*limit) return true;
    }
    return false;
}
}
