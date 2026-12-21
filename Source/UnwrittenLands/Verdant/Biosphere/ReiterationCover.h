#pragma once
#include "ShoulderStand.h"
#include "CrownContest.h"
#include "../Arbor/PalmarRelease.h"
#include <vector>
#include <array>
#include <span>

namespace Verdant::Biosphere::Woodland::ReiterationTrial
{
namespace A=Arbor::Reiteration;
namespace P=Arbor::PalmarRelease;
namespace C=CrownContest;
namespace L=LivingCanopy;
static_assert(A::Revision==11201 && P::Revision==11202 && A::StemRadiusM==.60 && A::StemHalfM==.15);
inline constexpr unsigned Hosts=ShoulderStand::Count+SugarStand::Count;
inline constexpr double Guard=2.*C::Pad,ReachM=5.95;
inline constexpr int Halo=5;
static_assert(3.08*(Halo+1.-.92)-.00002>2.*ReachM*1.06+Guard);

struct Donor
{
    unsigned Row,Carrier,Ordinal,Group;
};
struct Offer
{
    Donor Owner;
    Stem Tree;
    unsigned Sector;
    A::Fork Art;
    double Score,Priority;
};
struct Disc { double X,Y,R,Low,High; };
struct Cover
{
    std::array<Disc,256> Parts;
    unsigned Count=0;
    std::span<const Disc> Read() const {return {Parts.data(),Count};}

    // XY chord split at most 25 mm apart. Its midpoint plus half the
    // chord encloses every swept cross-section, including both ends.
    // Use this same unpadded cover for original wood, ties and host reads.
    bool Set(const Offer& a)
    {
        Count=0;
        const auto& p=a.Tree;
        const double s=p.Scale,t=p.Yaw*C::Degrees,c=s*std::cos(t),d=s*std::sin(t);
        if (!(s>=.90 && s<=1.06 && p.Yaw>=0. && p.Yaw<=360.)) return false;
        const auto at=[&](A::Point q){
            return A::Point{p.X+c*q.X-d*q.Y,p.Y+d*q.X+c*q.Y,p.Z+s*q.Z};
        };
        auto b=at(a.Art.Path.front());
        for (unsigned i=1;i<a.Art.Path.size();++i)
        {
            const auto e=at(a.Art.Path[i]);
            const double x=e.X-b.X,y=e.Y-b.Y,z=e.Z-b.Z,len=std::hypot(x,y);
            if (!(z>0. && len>=0. && len<3.)) return false;
            const unsigned n=std::max(1u,unsigned(std::ceil(len/.025)));
            if (Count+n>=Parts.size()) return false;
            for (unsigned j=0;j<n;++j)
            {
                const double m=(j+.5)/n;
                Parts[Count++]={b.X+x*m,b.Y+y*m,s*A::StemRadiusM+len/(2.*n),
                    b.Z+z*j/n-s*A::StemHalfM,b.Z+z*(j+1)/n+s*A::StemHalfM};
            }
            b=e;
        }
        const auto& h=a.Art.Head; // Full only, never the smaller Hard radius.
        const auto q=at({h.X,h.Y,h.LowM});
        Parts[Count++]={q.X,q.Y,h.RadiusM*s,q.Z,p.Z+h.HighM*s};
        for (const auto& v:Read())
            if (!(v.Low<=v.High && v.R>0. && std::hypot(v.X-p.X,v.Y-p.Y)+v.R<=s*ReachM+1.e-9))
                return false;
        return true;
    }
};

inline bool Touch(const Disc& a,const Disc& b)
{
    return a.Low<=b.High+Guard && b.Low<=a.High+Guard &&
        std::hypot(a.X-b.X,a.Y-b.Y)<=a.R+b.R+Guard;
}
inline bool Touch(const Cover& a,const Cover& b)
{
    for (const Disc& p:a.Read()) for (const Disc& q:b.Read()) if (Touch(p,q)) return true;
    return false;
}

// A103 belongs to the retained original geometry only. For each slab
// a separating plane suffices. If unavailable retain the full radial bound.
enum class Contact { Clear,Axis,Head };
inline Contact Old(const Cover& a,const Stem& p,const C::Span& shape)
{
    const double s=p.Scale;
    const auto& bands=shape.Model->Bands;
    for (const auto& v:a.Read())
    {
        const double x=v.X-p.X,y=v.Y-p.Y,r=v.R+Guard,dist=std::hypot(x,y);
        if (dist>r+shape.Peak || v.Low>p.Z+s*bands.back().HighM+Guard) continue;
        for (unsigned i=0;i<bands.size();++i)
        {
            const auto& b=bands[i];
            if (v.High+Guard<p.Z+s*b.LowM) break;
            if (v.Low>p.Z+s*b.HighM+Guard || dist>r+s*b.RadiusM) continue;
            bool apart=false;
            if (shape.Planes)
                for (unsigned k=0;k<16;++k)
                {
                    const double t=(p.Yaw+22.5*k)*C::Degrees;
                    if (x*std::cos(t)+y*std::sin(t)>r+.001*s*shape.Planes->Rows[i].Full[k])
                    {apart=true;break;}
                }
            if (!apart) return &v==&a.Parts[a.Count-1] ? Contact::Head : Contact::Axis;
        }
    }
    return Contact::Clear;
}
inline double Light(const L::Signal& site,double yaw,unsigned sector)
{
    const double x=yaw/45.+sector;
    const unsigned k=unsigned(x),i=k%8,j=(k+1)%8;
    const double b=x-k;
    const auto at=[&](const auto& a){return (1.-b)*a[i]+b*a[j];};
    return .64*at(site.Light)+.36*at(site.Free);
}
inline bool Beats(const Offer& a,const Offer& b)
{
    return a.Priority>b.Priority || (a.Priority==b.Priority && a.Tree.Id<b.Tree.Id);
}
}
