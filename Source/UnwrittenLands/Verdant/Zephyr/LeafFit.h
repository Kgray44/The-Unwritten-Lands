#pragma once
#include "Blade.h"
#include "LeafSlide.h"

namespace Verdant::Zephyr::LeafSlide
{
// Endpoints are the same folded polygons used by Blade, before visibility
// scaling. Include the pivot so every smaller draw stays in the same hull.
struct Fold
{
    std::array<V,Stride> Offset;
    explicit Fold(const Flake& f)
    {
        const auto fan=Blade(f,1.);
        for (int i=0;i<Stride;++i) Offset[i]=fan[i].Point-f.P;
    }
    double Support(V outward) const
    {
        double low=0.;
        for (const V v:Offset) low=std::min(low,Dot(v,outward));
        return low;
    }
};

template<class Section>
V Radial(const Section& s,V p)
{
    const V axis=s.B-s.A;
    return p-(s.A+axis*std::clamp(Dot(p-s.A,axis)/axis.Squared(),0.,1.));
}

// Find a common separating plane for each nearby capsule.
// The two polygons and all straight interpolants of corresponding points
// stay outside that capsule. Also clear the next step's radial planes so
// a turning blade can continue sliding around the trunk.
template<class Sample>
Result Fit(const Sample& site,const Flake& prior,Flake& f)
{
    if (!f.Active() || !f.Parent || f.State!=Phase::Air || f.Type>Kind::Samara ||
        !(f.Length>0. && f.Length<=.13)) return Result::Free;
    const V start=site.Axes(prior.P-site.Origin);
    const V finish=site.Axes(f.P-site.Origin);
    if (std::min(start.X,finish.X)>6.3 || std::max(start.X,finish.X)<-.2 ||
        std::min(start.Y,finish.Y)>.5 || std::max(start.Y,finish.Y)<-.5 ||
        std::min(start.Z,finish.Z)>.7 || std::max(start.Z,finish.Z)<-.3) return Result::Free;
    const double travel=std::sqrt((f.P-prior.P).Squared());
    const double reach=.59*f.Length;
    bool nearby=false;
    for (const auto& s:site.Bole)
    {
        const double range=s.Radius+reach+travel;
        if (Radial(s,start).Squared()<=range*range) {nearby=true;break;}
    }
    if (!nearby) return Result::Free;
    const Fold old(prior),now(f);
    const auto world=[&](V v){return (site.Forward*v.X+site.Side*v.Y+site.Up*v.Z).Unit();};
    constexpr double skin=.0001;
    V next=f.P;
    bool touched=false;
    // Adjacent sections can both be active. Resolve the union, damping
    // only once per update even at a seam. Refuse an unresolved overlap.
    for (int pass=0;pass<=3;++pass)
    {
        bool changed=false;
        for (const auto& s:site.Bole)
        {
            const V radial=Radial(s,start);
            const double distance=std::sqrt(radial.Squared());
            if (distance<=s.Radius) return Result::Embedded;
            const V step=next-prior.P;
            if (distance>s.Radius+reach+std::sqrt(step.Squared())) continue;
            V normal=world(radial);
            double before=distance-s.Radius+old.Support(normal);
            if (before< -1.e-8) return Result::Embedded;
            double margin=distance-s.Radius+Dot(step,normal)+now.Support(normal);
            // A tangent at the old centre can falsely stop a fast leaf
            // passing the rounded end of a log. Try other supporting planes
            // only when blocked, and require the whole old fold to clear.
            if (margin<0.)
            {
                for (const double t:{1.,.5,.25,.75})
                {
                    const V axis=Radial(s,start+site.Axes(step)*t).Unit();
                    if (axis.Squared()<.999999) continue;
                    const V test=world(axis);
                    const double origin=std::min(Dot(start-s.A,axis),Dot(start-s.B,axis))-s.Radius;
                    const double was=origin+old.Support(test);
                    if (was<0.) continue;
                    const double candidate=origin+Dot(step,test)+now.Support(test);
                    if (candidate<=margin) continue;
                    margin=candidate;
                    normal=test;
                    before=was;
                    if (margin>=0.) break;
                }
            }
            const auto correct=[&](V n,double after)
            {
                if (after>=0.) return;
                if (!touched)
                {
                    const double remaining=-after/(std::max(0.,before)-after);
                    next=next-(step-n*Dot(step,n))*(.18*remaining);
                    f.Velocity=f.Velocity*.82;
                }
                f.Velocity=f.Velocity-n*std::min(0.,Dot(f.Velocity,n));
                next=next+n*(skin-after);
                touched=changed=true;
            };
            correct(normal,margin);
            const V end=Radial(s,site.Axes(next-site.Origin));
            const double length=std::sqrt(end.Squared());
            if (length<=s.Radius) return Result::Embedded;
            const V facing=world(end);
            correct(facing,length-s.Radius+now.Support(facing));
        }
        if (!changed)
        {
            if (!touched) return Result::Free;
            f.P=next;
            return Result::Slide;
        }
    }
    return Result::Embedded;
}
}
