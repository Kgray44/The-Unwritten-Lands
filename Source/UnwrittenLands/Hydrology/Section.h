#pragma once
#include "../CoastRunoff.h"
#include <cmath>
#include <span>

namespace Confluence
{
// The solver owns the dry, signed cross-section targets. This view carries
// no water and cannot credit a port. Coordinates must share one XY frame.
struct FSection
{
    int Segment=-1;
    double Fraction=0., RateM3s=0.;
};

template<class Point>
FSection ProjectSection(std::span<const Point> line,std::span<const double> rates,
                        int subdivisions,double x,double y,double wet)
{
    if (line.size()<2 || subdivisions<1 || rates.empty() ||
        rates.size()%subdivisions || rates.size()/subdivisions>=line.size() ||
        !std::isfinite(x) || !std::isfinite(y) || !(wet>=0. && wet<=1.)) return {};
    FSection out;
    double best=0.;
    for (size_t j=1;j<line.size();++j)
    {
        const auto& a=line[j-1];
        const double dx=line[j].X-a.X,dy=line[j].Y-a.Y;
        const double square=dx*dx+dy*dy;
        if (!(square>0.) || !std::isfinite(square)) return {};
        const double u=std::clamp(((x-a.X)*dx+(y-a.Y)*dy)/square,0.,1.);
        const double ex=x-a.X-u*dx,ey=y-a.Y-u*dy;
        const double distance=ex*ex+ey*ey;
        if (!std::isfinite(distance)) return {};
        if (out.Segment<0 || distance<best)
        {
            best=distance;
            out.Segment=int(j-1);
            out.Fraction=u;
        }
    }
    // The submerged extension carries the last fitted supply. Never
    // attribute that supply to a winning ocean or dry bank sample.
    const double f=std::min((out.Segment+out.Fraction)*subdivisions,double(rates.size()-1));
    const auto k=size_t(f);
    const double a=rates[k],b=rates[std::min(k+1,rates.size()-1)];
    out.RateM3s=(a+(b-a)*(f-double(k)))*Coast::Supply(wet);
    return out.RateM3s>0. && std::isfinite(out.RateM3s) ? out : FSection{};
}
}
