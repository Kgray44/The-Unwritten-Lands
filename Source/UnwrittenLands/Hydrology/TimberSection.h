#pragma once
#include "../Verdant/Terra/Crossing.h"
#include "../Verdant/Terra/ProvinceSections.h"
#include "../Verdant/Terra/ProvinceUpper.h"

namespace Confluence::Timber
{
// One transverse slice through the proposed straight crossing, in island
// metres. Binding the site and water revision prevents mixing an earlier
// obstruction with a newly moved or withdrawn body. No flow or seat grant.
struct Span
{
    Terra::Province::Upper::Key Source;
    std::uint64_t Event,Revision;
    Terra::Woodland::Banks::Request Axis;
    double Z,Pitch;
    double Bottom(double along) const {return Z+Pitch*along;}
    bool operator==(const Span&) const=default;
};

struct Section
{
    Span Body;
    double StageM,DischargeM3s;
    double WetM2=0.,OccupiedM2=0.;
    double Opening() const {return WetM2-OccupiedM2;}
    // Fixed-stage continuity diagnostic only. With no opening left,
    // ponding or overflow needs a new solve, never an infinite jet.
    std::optional<double> MeanMps() const
    {
        if (!(Opening()>1.e-6)) return {};
        const double speed=DischargeM3s/Opening();
        if (!std::isfinite(speed)) return {};
        return speed;
    }
};

// Integral of the positive part of a linear ordinate over a unit interval.
inline double Positive(double a,double b)
{
    if (a<=0. && b<=0.) return 0.;
    if (a>=0. && b>=0.) return .5*(a+b);
    const double high=std::max(a,b);
    return .5*high*high/std::abs(b-a);
}

template<class Current>
std::optional<Section> Measure(const Terra::Province::Ground& g,const Span& s,
    double stage,double flow,const Current& current)
{
    namespace Cut=Terra::Province::Sections;
    namespace C=Terra::Woodland::Banks::Crossing;
    const auto& a=s.Axis;
    if (!s.Source.Matches(g) || !s.Event || !s.Revision || !(std::abs(stage)<=512.) ||
        !std::isfinite(flow) || !(std::abs(s.Z)<=512.) || !(std::abs(s.Pitch)<=.4) ||
        !(a.Length>2.*C::Pad && a.Length<=32.) || !(std::abs(std::hypot(a.DX,a.DY)-1.)<1.e-9) ||
        a!=C::Axis(a.X,a.Y,a.DX,a.DY,a.Length) || current(s)!=true) return {};
    const double half=.5*a.Length;
    const auto point=[&](double x){return Cut::Level{a.X+x*a.DX,a.Y+x*a.DY,stage};};
    Section out{s,stage,flow};
    const auto profile=Cut::Pieces(g,point(-half),point(half),
        [&](const Terra::Province::Triangle&,double t,double u,double p,double q){
            // Clip to the wet interval before subtracting the embedded
            // part of the trunk. Raw bed and timber are affine on each cut.
            if (p<=0. && q<=0.) return true;
            if (p<0.) {t+=(u-t)*p/(p-q);p=0.;}
            if (q<0.) {u=t+(u-t)*p/(p-q);q=0.;}
            const double x=stage-s.Bottom((t-.5)*a.Length);
            const double y=stage-s.Bottom((u-.5)*a.Length);
            const auto layer=[&](double h){
                return Positive(x-h,y-h)-Positive(x-p-h,y-q-h);
            };
            const double depth=.5*(p+q),occupied=layer(0.)-layer(C::Thickness);
            if (!(occupied>=-1.e-9 && occupied<=depth+1.e-9)) return false;
            const double width=(u-t)*a.Length;
            out.WetM2+=width*depth;
            out.OccupiedM2+=width*std::clamp(occupied,0.,depth);
            return true;
        });
    // Do not attribute a reach's entire discharge to a truncated section.
    const auto left=g.Face(a.X-half*a.DX,a.Y-half*a.DY);
    const auto right=g.Face(a.X+half*a.DX,a.Y+half*a.DY);
    if (!profile || !left || !right || !(out.WetM2>0.) ||
        left->Height(a.X-half*a.DX,a.Y-half*a.DY)<stage ||
        right->Height(a.X+half*a.DX,a.Y+half*a.DY)<stage || current(s)!=true) return {};
    return out;
}
}
