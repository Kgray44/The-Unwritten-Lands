#pragma once
#include "RegisteredSpan.h"

// V8 -> whole-world regression for one isolated reach of the 232 trial.
// No caller may use these synthetic levels for actual placement.
namespace Terra::Province::BankProof::Tributary
{
struct Witness
{
    int StationIndex;
    double X,Y,StageM,Z,Pitch,Air,Approach;
    std::array<double,4> Embed;
};
inline constexpr Witness Cases[]={
    {195,293.34016714692484,-74.87283605249883,21.032131693433975,
     21.49993385164687,.005320789424464154,.30616269074,.33861482543,
     {.01753418661,.15246581339,.01717684846,.15282315154}},
    {204,300.51136035612495,-44.730923620563026,19.463164064407685,
     19.955838646050807,-.010587167979640244,.34561669818,.36683783883,
     {.01302943464,.15697056536,.01533050289,.15466949711}}
};

inline B::Request Axis(const Ground& g,const Witness& w)
{
    if (!g.Valid() || g.Seed()!=232 || g.Bar()) return {};
    const auto arm=g.Course(2);
    const int i=w.StationIndex;
    if (i<1 || i+1>=int(arm.size())) return {};
    const auto& p=arm[i];
    if (!(std::hypot(p.X-w.X,p.Y-w.Y)<1.e-6 && std::abs(p.StageM-w.StageM)<1.e-6)) return {};
    const double dx=arm[i-1].Y-arm[i+1].Y,dy=arm[i+1].X-arm[i-1].X;
    const double n=std::hypot(dx,dy);
    if (!(n>.1)) return {};
    return B::Crossing::Axis(p.X,p.Y,dx/n,dy/n,9.);
}

struct Design
{
    const Ground& G;
    const Witness& W;
    double Rise;
    std::optional<Bounds> operator()(Upper::Key key,const Triangle& t) const
    {
        if (!key.Matches(G) || !(Rise>=0. && Rise<=.05)) return {};
        const double x=t.X+t.Step/3.,y=t.Y+t.Step/3.;
        if (std::hypot(x-W.X,y-W.Y)>8.) return {};
        const auto arm=G.Course(2);
        double lo=1.e6,hi=-1.e6,nearM=1.e6;
        // Distance is 1-Lipschitz, so only segments within two radii
        // of the winner at the centroid could be closest on the parent.
        // Use the actual maximum centroid-to-vertex distance sqrt(5)/3.
        for (int pass=0;pass<2;++pass)
        for (int i=1;i<int(arm.size());++i)
        {
            const auto& a=arm[i-1];const auto& b=arm[i];
            const double len=b.AlongM-a.AlongM;
            if (!(len>0.)) return {};
            if (std::hypot(a.X-W.X,a.Y-W.Y)>=17.+len) continue;
            const double u=(b.X-a.X)/len,v=(b.Y-a.Y)/len;
            const double s=std::clamp((x-a.X)*u+(y-a.Y)*v,0.,len);
            const double d=std::hypot(x-a.X-s*u,y-a.Y-s*v);
            if (!pass) {nearM=std::min(nearM,d);continue;}
            if (d>nearM+2.*std::sqrt(5.)/3.+1.e-9) continue;
            const double f=(t.X-a.X)*u+(t.Y-a.Y)*v;
            for (double at:{f,f+t.Step*u,f+t.Step*v})
            {
                const double z=a.StageM+(b.StageM-a.StageM)*std::clamp(at/len,0.,1.);
                lo=std::min(lo,z);hi=std::max(hi,z);
            }
        }
        if (!(hi>=lo && lo>1.25)) return {};
        lo-=1.e-9;hi+=Rise+1.e-9;
        return Bounds{{key,t,{hi,hi,hi}},{lo,lo,lo}};
    }
};
}
