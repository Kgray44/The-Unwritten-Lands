#pragma once
#include "Drift.h"

namespace Verdant::Zephyr::LeafSlide
{
// A finite airborne leaf sweeps against the six already installed stem
// capsules. Ground and water retain the last word in Pool::Advance.
inline double Dot(V a,V b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}

struct Hit
{
    double Time=2.;
    V Normal{};
    bool Inside=false;

    // First inward crossing of a sphere, or of the radial circle in
    // the plane perpendicular to a cylinder. Endpoints include both caps.
    double Entry(V q,V d,double r) const
    {
        const double a=d.Squared(),b=-Dot(q,d),c=q.Squared()-r*r;
        const double disc=b*b-a*c;
        return b>0. && c>=0. && disc>0. ? c/(b+std::sqrt(disc)) : 2.;
    }

    void Sweep(V p,V step,V a,V b,double r)
    {
        const V line=b-a,offset=p-a;
        const double len2=line.Squared();
        const double u=Dot(offset,line)/len2;
        if ((offset-line*std::clamp(u,0.,1.)).Squared()<r*r) {Inside=true;return;}
        const double v=Dot(step,line)/len2;
        const V radial=offset-line*u,delta=step-line*v;
        const double t=Entry(radial,delta,r);
        if (t<Time && t<=1. && u+t*v>=0. && u+t*v<=1.)
        {
            Time=t;
            Normal=(radial+delta*t).Unit();
        }
        for (const V q:{offset,p-b})
        {
            const double cap=Entry(q,step,r);
            if (cap<Time && cap<=1.) {Time=cap;Normal=(q+step*cap).Unit();}
        }
    }
};

enum class Result { Free, Slide, Embedded };

template<class Sample>
Result Deflect(const Sample& site,V start,Flake& f)
{
    if (!f.Active() || !f.Parent || f.State!=Phase::Air || f.Type>Kind::Samara ||
        !(f.Length>0. && f.Length<=.13)) return Result::Free;
    const V from=site.Axes(start-site.Origin),to=site.Axes(f.P-site.Origin);
    // Whole chord exclusion for the 451 stem including the largest leaf.
    if (std::min(from.X,to.X)>6.3 || std::max(from.X,to.X)<-.2 ||
        std::min(from.Y,to.Y)>.5 || std::max(from.Y,to.Y)<-.5 ||
        std::min(from.Z,to.Z)>.7 || std::max(from.Z,to.Z)<-.3) return Result::Free;
    V at=from,step=to-from;
    const auto world=[&](V v){return site.Forward*v.X+site.Side*v.Y+site.Up*v.Z;};
    // Full fan envelope, independent of visibility fade and camera range.
    const double radius=.59*f.Length;
    bool touched=false;
    for (int pass=0;pass<3;++pass)
    {
        Hit contact;
        for (const auto& s:site.Bole)
            contact.Sweep(at,step,s.A,s.B,s.Radius+radius);
        // No ejection from the wrong side on a new or stale starting overlap.
        if (contact.Inside)
        {
            if (!touched) return Result::Embedded;
            break;
        }
        if (contact.Time>1.)
        {
            if (!touched) return Result::Free;
            at=at+step;
            break;
        }
        touched=true;
        // Stop 0.1 mm short along the incoming chord. Re-sweep the remaining
        // tangent against the other five sections before accepting any slide.
        at=at+step*std::max(0.,contact.Time-.0001/std::sqrt(step.Squared()));
        const auto tangent=[](V v,V n){return v-n*std::min(0.,Dot(v,n));};
        step=tangent(step,contact.Normal)*((1.-contact.Time)*.82);
        f.Velocity=tangent(f.Velocity,world(contact.Normal).Unit())*.82;
    }
    f.P=site.Origin+world(at);
    return Result::Slide;
}
}
