#pragma once
#include "TreeModel.h"
#include <algorithm>

// Original red spruce architecture. Coordinates in unscaled local cm.
// All tiers address these same woody nodes, including the replacement
// leader and broken tip. There is no library index in the growth graph.
namespace Verdant::Arbor::TreeModel
{
struct Point
{
    double X{},Y{},Z{};
    constexpr Point operator+(Point q) const {return {X+q.X,Y+q.Y,Z+q.Z};}
    constexpr Point operator-(Point q) const {return {X-q.X,Y-q.Y,Z-q.Z};}
    constexpr Point operator*(double k) const {return {X*k,Y*k,Z*k};}
};
struct Axis
{
    Point P[20]{};
    double Radius[20]{};
    unsigned Count{};
    void Add(Point p,double w) {P[Count]=p;Radius[Count++]=w;}
};
struct Limb
{
    Point P[5]{};
    double Bearing{},Reach{},Light{},Load{};
    unsigned Bud{},Parent{};
    bool Lost{};
};
struct Foot
{
    Point P[5]{};
    double Width{};
};
struct Graph
{
    Axis Stem,Relay;
    Foot Roots[7]{};
    Limb Arms[92]{};
    unsigned Count{},Fork{},Dead{};
    bool Snapped{};
    double Past{},Aperture{};
};

namespace Growth
{
inline constexpr double Tau=6.28318530717958647692;
inline constexpr Point Up{0.,0.,1.};
inline double Dot(Point a,Point b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
inline Point Cross(Point a,Point b)
{
    return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
}
inline Point Unit(Point a)
{
    const double d=Dot(a,a);
    return d>1.e-14 ? a*(1./std::sqrt(d)) : Point{1.,0.,0.};
}
inline Point Mix(Point a,Point b,double f){return a+(b-a)*f;}
inline Point Ray(double a){return {std::cos(a),std::sin(a),0.};}
inline double Clip(double v){return std::clamp(v,0.,1.);}
inline double Ease(double v){const double t=Clip(v);return t*t*(3.-2.*t);}
inline Point Station(const Axis& line,double z)
{
    for (unsigned j=1;j<line.Count;++j)
    {
        const auto a=line.P[j-1],b=line.P[j];
        if (z<=b.Z) return Mix(a,b,Clip((z-a.Z)/(b.Z-a.Z)));
    }
    return line.P[line.Count-1];
}
inline Point Along(const Limb& b,double t)
{
    const unsigned i=std::min(3u,unsigned(4.*t));
    return Mix(b.P[i],b.P[i+1],4.*t-i);
}

// Addressable bud draws. Adding a tertiary shoot cannot advance an axis
// stream, change another limb or change the next plant.
struct Draw
{
    std::uint64_t Key;
    double operator()(unsigned id,unsigned channel=0) const
    {
        return double(Seed::Mix(Key+0x9e3779b97f4a7c15ull*(1ull+id+65536ull*channel))>>40)/16777216.;
    }
    double Signed(unsigned id,unsigned channel=0) const {return 2.*(*this)(id,channel)-1.;}
};

inline void Roots(Graph& g,const Draw& d,Point slope,Point lee,double load)
{
    const double origin=Tau*d(60);
    for (unsigned i=0;i<7;++i)
    {
        auto& root=g.Roots[i];
        const double a=origin+Tau*(i+.21*d.Signed(61+i))/7.;
        const auto dir=Ray(a);
        const double balance=Dot(dir,slope)*.23-Dot(dir,lee)*.17*load;
        const double vigour=Clip(.50+.42*d.Signed(70+i)+balance);
        const double length=70.+37.*vigour;
        const double bend=d.Signed(78+i)*.22;
        root.Width=5.+5.3*vigour;
        const Point anchor{4.,-2.,0.};
        root.P[0]=anchor+dir*8.+Up*(25.+18.*vigour);
        root.P[1]=anchor+Ray(a+bend*.38)*21.+Up*(11.+17.*vigour);
        root.P[2]=Ray(a+bend)*(.46*length)+Up*(1.+10.*vigour+3.*d.Signed(88+i));
        root.P[3]=Ray(a-.37*bend)*(.72*length)-Up*(.23*length);
        root.P[4]=Ray(a+.25*bend)*length-Up*(.56*length+2.);
    }
}

inline void Crown(Graph& g,const Draw& d,unsigned parent,unsigned years,
                  double enclosure,double exposure,double age)
{
    const auto& axis=parent ? g.Relay : g.Stem;
    const double first=parent ? axis.P[0].Z+48. : 248.+40.*enclosure+16.*d(33);
    const double last=axis.P[axis.Count-1].Z-((g.Snapped && !parent) ? 53. : 33.);
    const double step=(last-first)/(years-1);
    const double phase=d(31+parent)*Tau;
    for (unsigned year=0;year<years;++year)
    {
        const unsigned k=256+512*parent+year*16;
        const double angle=phase+year*2.39996323+.42*d.Signed(k);
        const double level=first+step*(year+(year && year+1<years ? .14*d.Signed(k,1) : 0.));
        const unsigned buds=(parent ? 3u : 4u)+unsigned(d(k,2)*2.);
        for (unsigned j=0;j<buds;++j)
        {
            const unsigned id=k+j+1;
            const bool spur=year && j==0 && d(id,1)<.74;
            const double z=level+step*(.15*d.Signed(id,2)-(spur ? .49 : 0.));
            const auto& leader=g.Snapped ? g.Relay : g.Stem;
            const double u=Clip((z-240.)/(leader.P[leader.Count-1].Z-240.));
            const double a=angle+Tau*(j+.20*d.Signed(id,3))/buds;
            const double open=std::cos(a-g.Aperture),early=std::cos(a-g.Past);
            const double shaded=Clip(-.65*early-.35*open)*enclosure*(1.-u);
            const double inside=g.Fork && z>g.Relay.P[0].Z && !g.Snapped ?
                Clip((parent ? -1. : 1.)*open) : 0.;
            if (inside>.77 && year+1<years) continue;
            Limb& limb=g.Arms[g.Count++];
            limb.Parent=parent;
            limb.Bud=id;
            limb.Light=u;
            limb.Load=(1.-Ease((z-255.)/158.))*(.18+.82*d(id,5));
            limb.Lost=year>0 && (shaded>.22+.24*d(id,6) ||
                d(id,7)<(.012+.051*exposure+.026*age)*(1.-u));
            if (limb.Lost) ++g.Dead;
            const double tip=Ease((u-.27)/.75);
            const double span=(218.-174.*tip)*(.85+.25*d(id,8))*(.92+.10*age);
            double length=span*(1.+.16*open-.49*shaded-.55*inside)*(.65+.35*Ease((z-230.)/93.));
            if (parent && !g.Snapped) length*=.72;
            if (spur) length*=.66;
            if (limb.Lost) length=18.+23.*d(id,11);
            limb.Reach=length;
            const double turn=.26*std::sin(g.Aperture-a)+.19*d.Signed(id,9);
            limb.Bearing=a+turn;
            const double lift=.28*u-.066+.18*spur+.18*(1.-Ease((z-245.)/78.))
                             -.34*limb.Load+.085*d.Signed(id,10);
            const double sag=(.17-.128*u)*(.82+.31*age)*(1.-.5*limb.Load);
            const Point base=Station(axis,z);
            for (unsigned n=0;n<=4;++n)
            {
                const double t=.25*n;
                const double v=length*t*(lift-4.*sag*(1.-t)+.121*t*t*t*t);
                limb.P[n]=base+Ray(a+turn*t)*(t*length)+Up*std::max(v,201.-z);
            }
        }
    }
}
}

// Caller validates Plan first. The maximum is 14 x 5 primary laterals
// plus 5 x 4 on the auxiliary leader. No topology or camera inputs.
inline Graph Grow(const Plan& p)
{
    using namespace Growth;
    Graph g{};
    const Draw d{p.Key};
    const auto q=[&](unsigned i){return double(p.Traits[i])*.0001;};
    const double yaw=double(p.Traits[1])*Tau/3600.;
    const Point east=Ray(-yaw),north=Cross(Up,east);
    const Point gap=east*q(8)+north*q(9),lee=east*q(10)+north*q(11);
    const Point slope=east*q(12)+north*q(13);
    const double exposure=q(2),age=q(3),solar=q(5),enclosure=q(6),water=q(7);
    const Point freeSide=gap*.94+Ray(Tau*d(1))*(.31+.36*solar)+lee*(exposure*.55);
    g.Aperture=std::atan2(freeSide.Y,freeSide.X);
    g.Past=Tau*d(2);
    Roots(g,d,slope,lee,exposure);
    const double height=921.+103.*age+37.*water+32.*d.Signed(3);
    // Fork and injury are separate developmental events.
    const bool split=d(4)<.18+.31*exposure+.18*age;
    g.Snapped=split && d(5)<.22+.52*exposure;
    g.Fork=split ? 11+unsigned(d(6)*4.) : 0;
    const Point foot{4.,-2.,0.};
    const auto basal=Ray(g.Past);
    const auto gapSide=Ray(g.Aperture);
    const double bend=1.15+1.95*d(7);
    auto& stem=g.Stem;
    for (double z:{-72.,0.,18.,35.,56.,80.,104.,128.,156.,304.,430.})
    {
        const double crook=Ease((z-128.)/302.);
        const double flare=Clip(1.-std::max(0.,z)/56.);
        stem.Add(foot+Up*z+basal*(bend*crook),16.+14.*flare*flare-3.8*crook);
    }
    for (unsigned i=1;i<=8;++i)
    {
        const double t=(i+.19*d.Signed(10+i)*(i<8))/8.;
        const double z=430.+(height-430.)*t;
        const Point older=basal*(bend+(28.+34.*enclosure)*std::sin(3.82*t));
        const Point recent=gapSide*((41.+33.*solar)*Ease((t-.24)/.76))+lee*(47.*exposure*t*t);
        const double taper=.66+11.54*(1.-t*(.79+.21*t));
        stem.Add(foot+Up*z+older+recent,taper*(split && 10+i>g.Fork ? .79 : 1.));
        if (g.Snapped && 10+i==g.Fork)
        {
            stem.Add(stem.P[g.Fork]+Up*28.+basal*4.,.74*taper);
            break;
        }
    }
    if (split)
    {
        const auto base=stem.P[g.Fork];
        const double rise=height-base.Z-(g.Snapped ? 0. : 31.+45.*d(40));
        const double width=stem.Radius[g.Fork]*(g.Snapped ? .81 : .62);
        const Point heading=Ray(g.Aperture+.52*d.Signed(41));
        for (double f:{0.,.11,.26,.51,.79,1.})
            g.Relay.Add(base+heading*((65.+24.*d(42))*f*(2.-f))+Up*(rise*f)
                        +basal*(28.*f*(1.-f)),.52+(width-.52)*(1.-f));
    }
    Crown(g,d,0,g.Snapped ? 9u : 12u+unsigned(3.*d(44)),enclosure,exposure,age);
    if (split) Crown(g,d,1,5,enclosure,exposure,age);
    return g;
}
}
