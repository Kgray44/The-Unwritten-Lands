#pragma once
#include "Verdant/Terra/ProvinceUpper.h"
#include "Verdant/Terra/Crossing.h"

// Diagnostic only. A fixed line from ProvinceBanks still requires current
// water coverage on every touched parent, even on the opposite bank.
// This never produces a V13 Seat, world grant or a fitted water surface.
namespace Terra::Province::BankProof
{
namespace B=Woodland::Banks;
struct Bounds
{
    Upper::Envelope UpperFace;
    // Affine lower level valid over this triangle and acquisition interval.
    // Require lower depth over the channel at the section origin.
    std::array<double,3> LowM;
};
struct End
{
    double Shallow=1.e6,Deep=-1.e6,Grade=0.,LowStep=1.e6,HighStep=-1.e6;
};
struct Audit
{
    Upper::Key Input;
    B::Request Axis;
    double Z,Pitch,Air=1.e6;
    std::array<End,2> Ends{};
    std::array<B::Station,34> Interior{};
};

namespace Detail
{
struct Source
{
    std::optional<Triangle> operator()(Upper::Key,const Triangle& t) const {return t;}
};

// Quarter-metre subdivisions reuse the old Band clipper. Select a parent
// by an interior point and evaluate ALL corners on that one parent. A
// neighbour across a diagonal may have a different certified water bound.
template<class Land,class Read,class Surface=Source>
std::optional<B::Triangle> Split(const Land& g,Upper::Key k,int ox,int oy,int i,int j,int d,
                                 const Read& read,const Surface& surface={})
{
    if (d!=1 && d!=-1) return {};
    const auto face=g.Face(ox+.25*(i+d/3.),oy+.25*(j+d/3.));
    if (!face || (face->Step!=1 && face->Step!=-1)) return {};
    const auto& t=*face;
    const std::optional<Bounds> e=read(k,t);
    if (!e || e->UpperFace.Source!=k || e->UpperFace.Bed!=t) return {};
    // The bounds stay absolute and tied to the original parent. Recompute
    // the wet/dry intersection against each physical representation.
    const std::optional<Triangle> bed=surface(k,t);
    if (!bed || bed->X!=t.X || bed->Y!=t.Y || bed->Step!=t.Step) return {};
    const auto& low=e->LowM;
    const auto& high=e->UpperFace.HighM;
    for (int a=0;a<3;++a)
        if (!(low[a]>=-512. && low[a]<=high[a] && high[a]<=512.)) return {};
    B::Triangle tri{};
    for (int a=0;a<3;++a)
    {
        const double x=ox+.25*(i+d*(a==1)),y=oy+.25*(j+d*(a==2));
        const double u=(x-t.X)*t.Step,v=(y-t.Y)*t.Step;
        if (!(u>=0. && v>=0. && u+v<=1.)) return {};
        const double z=bed->Height(x,y);
        const auto at=[&](const auto& levels){
            return (1.-u-v)*levels[0]+u*levels[1]+v*levels[2]-z;
        };
        tri[a]={z,z,at(low),at(high)};
        if (!tri[a].Valid()) return {};
    }
    return tri;
}

// Axis is in global metres. Read must veto modified parents and include
// every overlapping source, its upper envelope and immutable interval.
// Return the actual two pad intervals and per-strip departures. No search
// for a more favourable bearing, sill or stage on a failed candidate.
template<class Read,class Current,class Surface>
std::optional<Audit> InspectOn(const Ground& g,Upper::Key k,const B::Request& axis,
    double z,double pitch,const Read& read,const Current& current,const Surface& surface)
{
    namespace C=B::Crossing;
    if (!k.Matches(g) || axis!=C::Axis(axis.X,axis.Y,axis.DX,axis.DY,9.) ||
        !(std::abs(axis.X)<Half-7 && std::abs(axis.Y)<Half-7 &&
          std::abs(std::hypot(axis.DX,axis.DY)-1.)<1.e-9 &&
          z>1.25 && z<120. && std::abs(pitch*axis.Length)<=axis.MaxRise) ||
        current(k)!=true) return {};
    const int ox=int(std::floor(axis.X)),oy=int(std::floor(axis.Y));
    B::Request r=axis;r.X-=ox;r.Y-=oy;
    const auto face=[&](B::Stamp,int i,int j,int d){
        return Split(g,k,ox,oy,i,j,d,read,surface);
    };
    // Use the same exact lower certificate on the containing subtriangle.
    const int i=int(4.*r.X),j=int(4.*r.Y);
    const int d=(4.*r.X-i)+(4.*r.Y-j)<=1.?1:-1;
    const int u=i+(d<0),v=j+(d<0);
    const auto centre=face({},u,v,d);
    if (!centre) return {};
    const auto& t=*centre;
    if (!(t[0].Lower+d*(4.*r.X-u)*(t[1].Lower-t[0].Lower)+
          d*(4.*r.Y-v)*(t[2].Lower-t[0].Lower)>.04)) return {};
    Audit out{k,axis,z,pitch};
    const double half=.5*r.Length,run=half-r.Pad;
    for (int sign:{-1,1})
    {
        auto& e=out.Ends[sign>0];
        const double a=sign*run,b=sign*half,c=sign*(half+r.Run);
        const auto pad=[&](double s,double bed,bool wet){
            if (wet) return false;
            const double embed=bed-(z+pitch*s);
            e.Shallow=std::min(e.Shallow,embed);
            e.Deep=std::max(e.Deep,embed);
            return true;
        };
        const auto step=[&](double s,double bed,bool wet){
            if (wet) return false;
            const double h=z+pitch*s+C::Thickness-bed;
            e.LowStep=std::min(e.LowStep,h);e.HighStep=std::max(e.HighStep,h);
            return true;
        };
        if (!B::Detail::Band({},r,std::min(a,b),std::max(a,b),r.Width,face,pad,e.Grade) ||
            !B::Detail::Band({},r,std::min(b,c),std::max(b,c),r.Lane,face,
                [](double,double,bool wet){return !wet;},e.Grade) ||
            !B::Detail::Band({},r,b,b,C::Tread,face,step,e.Grade) ||
            !(e.Shallow>=r.MinEmbed && e.Deep<=r.MaxEmbed && e.Deep>=e.Shallow &&
              e.LowStep>=C::Thickness-r.MaxEmbed && e.HighStep<=C::Thickness-r.MinEmbed &&
              e.LowStep<=e.HighStep && e.Grade<=r.MaxApproachGrade)) return {};
    }
    for (int n=0;n<int(out.Interior.size());++n)
    {
        const auto along=[&](int j){return run*(2.*j/double(out.Interior.size())-1.);};
        auto& a=out.Interior[n];
        a={along(n),along(n+1),1.e6,-1.e6,{}};
        const auto gap=[&](double s,double level,bool wet){
            const double h=z+pitch*s-level;
            if (wet)
            {
                a.WaterGap=std::min(a.WaterGap.value_or(1.e6),h);
                out.Air=std::min(out.Air,h);
                return h>=r.Clearance;
            }
            a.MinGap=std::min(a.MinGap,h);a.MaxGap=std::max(a.MaxGap,h);
            return h>=-r.MaxEmbed;
        };
        double grade=0.;
        if (!B::Detail::Band({},r,a.Begin,a.End,r.Width,face,gap,grade) ||
            !(a.MinGap<=a.MaxGap)) return {};
    }
    if (out.Air>=1.e6 || current(k)!=true) return {};
    return out;
}
}

template<class Read,class Current>
std::optional<Audit> Inspect(const Ground& g,Upper::Key k,const B::Request& axis,
                            double z,double pitch,const Read& read,const Current& current)
{
    return Detail::InspectOn(g,k,axis,z,pitch,read,current,Detail::Source{});
}
}
