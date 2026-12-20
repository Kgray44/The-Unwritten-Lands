#pragma once
#include "CopseEdge.h"

namespace Verdant::BankFringe
{
// One native bank family. Sample orientation once at the first approved
// sibling. Later siblings can lean along the slope, never seek a viewer.
// No change to proposed radius or draws. All masks run at the final XY.
struct Slope
{
    double X=0.,Y=0.,Bias=0.;
    static Slope At(double nx,double ny,double nz,double shade)
    {
        if (!(nz>.0 && nz<=1. && shade>=0. && shade<=1. && std::isfinite(nx+ny))) return {};
        const double length=std::hypot(nx,ny);
        if (!(length>0.) || !std::isfinite(length)) return {};
        const double grade=length/nz;
        const double g=std::clamp((grade-.08)/.30,0.,1.);
        // Leave gaps in low forest light and break the tendency to form
        // parallel rows on very steep grades. Never collapse the normal.
        const double halfLight=4.*shade*(1.-shade);
        return {nx/length,ny/length,(.31+.22*halfLight)*g*g*(3.-2.*g)};
    }

    CopseEdge::Point Place(CopseEdge::Point first,CopseEdge::Point at) const
    {
        if (Bias<=0.) return at;
        const double u=at.X-first.X,v=at.Y-first.Y;
        const double depth=(u*X+v*Y)*Bias;
        const double east=u-depth*X,north=v-depth*Y;
        const double length=std::hypot(east,north);
        if (!(length>0.)) return at;
        const double ratio=std::hypot(u,v)/length;
        return {.001*std::round(1000.*(first.X+east*ratio)),
                .001*std::round(1000.*(first.Y+north*ratio))};
    }
};
}
