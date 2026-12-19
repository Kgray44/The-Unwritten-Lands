#pragma once
#include "Colonies.h"

namespace Verdant::Biosphere::Woodland
{
// Metres from the island origin, tangent slopes dz/dx and dz/dy.
// Pivot exactly on the plane. The models already contain their own sink.
struct Fit
{
    double Z,East,North,Residual;
    bool operator==(const Fit&) const=default;
};

// Only for owner-confirmed uncarved 4 m Valley faces. Never use on a
// mixed grid, creek bed or an edited support. Caller retains all vetoes.
inline std::optional<Fit> DryContact(const World& w,const Bud& b,double actualZ,bool wholeDry)
{
    const double x=b.X,y=b.Y,r=b.SupportM;
    if (!wholeDry || !(r>0. && r<=.75 && b.MaxGrade>0. && b.ReliefM>0. && actualZ>1.2 &&
        x>=-511. && x<=511. && y>=-511. && y<=511.)) return {};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (w.TrialFloor && !w.TrialFloor->Preserved(x,y,r)) return {};
#endif
    const auto site=w.At(x,y);
    if (!site || !Usable(*site) || std::abs(site->ElevationM-actualZ)>.00001 ||
        site->ChannelM<10. || site->CoastM<2.) return {};
    const double a=-site->NormalX/site->NormalZ,c=-site->NormalY/site->NormalZ;
    if (a*a+c*c>b.MaxGrade*b.MaxGrade) return {};
    double peak=0.;
    const auto probe=[&](double u,double v)
    {
        const auto p=w.At(u,v);
        if (!p || !std::isfinite(p->ElevationM)) return false;
        const double error=std::abs(p->ElevationM-actualZ-(u-x)*a-(v-y)*c);
        peak=std::max(peak,error);
        return error<=b.ReliefM;
    };
    // Bound the whole projected support by a square. On each clipped
    // triangle the error is affine. Its extrema are square corners, grid
    // vertices and intersections with x, y and x+y lattice lines.
    const double lo=x-r,hi=x+r,bottom=y-r,top=y+r;
    const double gx=4.*std::ceil(lo*.25),gy=4.*std::ceil(bottom*.25);
    if (gx<=hi && gy<=top && !probe(gx,gy)) return {};
    for (double u:{lo,hi})
    {
        if (!probe(u,bottom) || !probe(u,top)) return {};
        if (gy<=top && !probe(u,gy)) return {};
        const double cross=4.*std::ceil((u+bottom)*.25)-u;
        if (cross<=top && !probe(u,cross)) return {};
    }
    for (double v:{bottom,top})
    {
        if (gx<=hi && !probe(gx,v)) return {};
        const double cross=4.*std::ceil((lo+v)*.25)-v;
        if (cross<=hi && !probe(cross,v)) return {};
    }
    return Fit{actualZ,a,c,peak};
}
}
