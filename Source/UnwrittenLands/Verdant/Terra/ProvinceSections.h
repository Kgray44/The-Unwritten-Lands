#pragma once
#include "ProvinceGrid.h"

namespace Terra::Province::Sections
{
// A straight segment of a supplied reference level against the regular
// metre mesh. No wetness, stage, edits, crossing or navigation authority.
// A changed triangle requires its own certified edge set.
struct Level {double X,Y,StageM;};
struct Profile
{
    double LengthM=0.,MinimumM=1.e6,MaximumM=-1.e6,MinAtM=0.,WetM=0.;
    std::optional<double> FirstDryM;
    bool Reenters=false;
    int Pieces=0;
};

// Visitor receives the clipped triangle, fractions along the full line
// and signed gaps at its ends. Treat the batch as tentative until success.
template<class Land,class Visit>
inline std::optional<Profile> Pieces(const Land& g,Level a,Level b,const Visit& visit)
{
    const double dx=b.X-a.X,dy=b.Y-a.Y;
    Profile out{};
    out.LengthM=std::hypot(dx,dy);
    if (!g.Valid() || !Detail::Inside(a.X,a.Y) || !Detail::Inside(b.X,b.Y) ||
        !(out.LengthM>0. && out.LengthM<=32.+1.e-10 && std::abs(a.StageM)<=512. && std::abs(b.StageM)<=512.)) return {};

    // x, y and x+y are the only three edge families. A 32 m segment
    // crosses at most 33 + 33 + 46 integer lines. No interval contains
    // a further extremum of (linear level minus linear bed).
    std::array<double,128> cuts;
    int count=0;
    cuts[count++]=0.;
    const auto split=[&](double start,double end){
        const double hi=std::max(start,end);
        for (int v=int(std::floor(std::min(start,end)))+1;v<hi;++v)
        {
            const double t=(v-start)/(end-start);
            if (t>0. && t<1.) cuts[count++]=t;
        }
    };
    split(a.X,b.X);split(a.Y,b.Y);split(a.X+a.Y,b.X+b.Y);
    cuts[count++]=1.;
    std::sort(cuts.begin(),cuts.begin()+count);
    double last=0.;
    for (int i=1;i<count;++i)
    {
        const double t=cuts[i-1],u=cuts[i],mid=.5*(t+u);
        if (t==u) continue;
        const auto face=g.Face(a.X+mid*dx,a.Y+mid*dy);
        if (!face || (face->Step!=1 && face->Step!=-1)) return {};
        const auto contains=[&](double f){
            const double m=(a.X+f*dx-face->X)*face->Step,n=(a.Y+f*dy-face->Y)*face->Step;
            return m>=-1.e-10 && n>=-1.e-10 && m+n<=1.+1.e-10;
        };
        if (!contains(t) || !contains(u)) return {};
        const auto gap=[&](double f){
            const double x=a.X+f*dx,y=a.Y+f*dy;
            const double h=a.StageM+f*(b.StageM-a.StageM)-face->Height(x,y);
            if (h<out.MinimumM) {out.MinimumM=h;out.MinAtM=f*out.LengthM;}
            out.MaximumM=std::max(out.MaximumM,h);
            return h;
        };
        const double p=gap(t),q=gap(u);
        if (!std::isfinite(p+q) || (out.Pieces && std::abs(p-last)>1.e-8)) return {};
        if (!visit(*face,t,u,p,q)) return {};
        last=q;
        ++out.Pieces;
        const double length=(u-t)*out.LengthM;
        if (!out.FirstDryM && p<=0.) out.FirstDryM=t*out.LengthM;
        if (out.FirstDryM && (p>0. || q>0.)) out.Reenters=true;
        if (p>0. && q>0.) out.WetM+=length;
        else if ((p>0.)!=(q>0.))
        {
            const double root=std::clamp(p/(p-q),0.,1.);
            out.WetM+=length*(p>0.?root:1.-root);
            if (!out.FirstDryM) out.FirstDryM=t*out.LengthM+root*length;
        }
    }
    return out;
}

template<class Land>
inline std::optional<Profile> Trace(const Land& g,Level a,Level b)
{
    return Pieces(g,a,b,[](const Triangle&,double,double,double,double){return true;});
}

struct Banks {Profile Left,Right;};

// Perpendicular to the centred station chord, left positive looking
// downstream. Stop at the first emergence and flag any later wet run.
// A missing FirstDryM does not imply a bank at the end of the transect.
template<class Land>
inline std::optional<Banks> Across(const Land& g,int reach,std::size_t i,double run=24.)
{
    const auto arm=g.Course(reach);
    if (arm.size()<3 || !i || i>=arm.size()-1 || !(run>0. && run<=32.)) return {};
    const auto& p=arm[i];
    const double x=arm[i-1].Y-arm[i+1].Y,y=arm[i+1].X-arm[i-1].X;
    const double n=std::hypot(x,y);
    if (!(n>.001)) return {};
    const auto side=[&](double s){
        return Trace(g,{p.X,p.Y,p.StageM},{p.X+s*x/n,p.Y+s*y/n,p.StageM});};
    const auto left=side(run),right=side(-run);
    if (!left || !right) return {};
    return Banks{*left,*right};
}
}
