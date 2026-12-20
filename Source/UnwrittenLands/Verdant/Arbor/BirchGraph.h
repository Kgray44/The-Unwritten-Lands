#pragma once
#include "BirchModel.h"
#include "TreeGraph.h"

// A63. All growth in local centimetres. Long shoots compete for light
// before tessellation. Spur positions live on the same parent in every LOD.
namespace Verdant::Arbor::BirchModel
{
namespace G=T::Growth;
using T::Point;
inline constexpr unsigned Axes=8,Nodes=4,Samples=64;
struct Bough
{
    T::Limb Main{},Twig[Nodes]{};
    unsigned Votes{},LongMask{};
    double Radius{};
};
struct Graph
{
    T::Axis Shaft{};
    T::Foot Roots[7]{};
    Bough Arms[Axes]{};
    unsigned Consumed{},Retired{},Spurs{};
};
namespace Detail
{
inline G::Draw Lineage(const Plan& p)
{
    return {T::Seed::Mix(p.Id^(std::uint64_t(Revision)<<32)^p.Form)};
}
struct Site
{
    G::Draw d;
    double age,exposure,shade,sun,water;
    Point gap,slope,lee;
};
inline Site Relative(const Plan& p)
{
    const auto q=[&](unsigned i){return .0001*p.Traits[i];};
    const Point east=G::Ray(-p.Traits[1]*G::Tau/3600.);
    const auto local=[&](unsigned i){return east*q(i)+G::Cross(G::Up,east)*q(i+1);};
    return {Lineage(p),q(3),q(2),q(6),q(5),q(7),local(8),local(12),local(10)};
}

// Smoothly consume the remaining clearance. The terminal foliage still
// has room above and beside these stations before reaching the WPO pad.
inline Point Inside(Point base,Point p)
{
    // The previous accepted joint is already bounded. Re-compressing
    // its absolute coordinates can make a short spur grow backwards.
    const double r=std::hypot(p.X,p.Y);
    const double start=std::max(266.,std::hypot(base.X,base.Y));
    const double top=std::max(1290.,base.Z),low=std::min(340.,base.Z);
    auto ease=[](double t,double space){return t*space/(space+t);};
    if (r>start)
    {
        const double factor=(start+ease(r-start,354.-start))/r;
        p.X*=factor;p.Y*=factor;
    }
    if (p.Z>top) p.Z=top+ease(p.Z-top,1360.-top);
    if (p.Z<low) p.Z=low-ease(low-p.Z,low-270.);
    return p;
}
inline void Bole(Graph& g,const Site& s)
{
    const auto d=s.d;
    const Point start{4.,-2.,0.};
    const Point old=G::Ray(G::Tau*d(7)),cross=G::Cross(G::Up,old);
    for (double z:{-54.,0.,15.,31.,56.,80.,104.,128.,180.,287.,372.,435.})
    {
        const double t=G::Ease((z-128.)/307.);
        const double flare=G::Clip(1.-std::max(0.,z)/56.);
        g.Shaft.Add(start+old*(2.1*t)+G::Up*z,16.+13.*flare*flare-2.55*t);
    }
    const double first=463.+51.*d(8)+109.*s.shade;
    const double last=1091.+104.*d(9)+58.*s.water+42.*s.shade-66.*s.exposure;
    for (unsigned i=0;i<Axes;++i)
    {
        const double t=(i+(i && i+1<Axes ? .22*d.Signed(10+i) : 0.))/(Axes-1);
        const double z=first+(last-first)*t;
        const double h=(z-435.)/(last-435.);
        const auto bend=old*(2.1+h*(26.+23.*d(19)))+
            cross*(h*(14.*std::sin(8.*h+G::Tau*d(20))+4.*d.Signed(21+i)))+
            s.lee*(30.*s.exposure*h*h);
        g.Shaft.Add(start+bend+G::Up*z,12.2-9.65*t+.41*d.Signed(30+i));
    }
    // Shallow lateral roots curve with the local grade. The terminal
    // crown of each section lies below even the adverse .52 cone.
    T::Graph roots{};
    G::Roots(roots,d,s.slope,s.lee,s.exposure);
    for (unsigned i=0;i<7;++i)
    {
        auto& a=g.Roots[i];
        a=roots.Roots[i];a.Width*=.86;
        for (unsigned j=1;j<=4;++j)
        {
            auto& p=a.P[j];
            p.X*=.78;p.Y*=.78;
            if (j==4) p.Z=-.56*std::hypot(p.X,p.Y)-2.;
            else p.Z+=.32*G::Dot(p,s.slope);
        }
    }
}

struct Target {Point P;double Light;bool Used;};
inline void Sky(Target (&sky)[Samples],const Site& s)
{
    const auto d=s.d;
    for (unsigned j=0;j<Samples;++j)
    {
        const unsigned id=600+j;
        const double h=(j/16+.14+.72*d(id,0))*.25;
        const Point dir=G::Ray(G::Tau*((j%16+.31*d.Signed(id,1))/16.+d(41)+.17*(j/16)));
        const double clear=G::Clip(.65+.23*s.sun-.51*s.shade+.42*G::Dot(s.gap,dir)+.22*h);
        const double r=(150.+176.*d(id,2))*(.58+.51*clear)*(1.-.29*h*h);
        sky[j]={dir*r+s.gap*(72.*(.45+h))+G::Up*(416.+905.*h+80.*s.shade),
                .08+.92*clear,false};
    }
}

inline void Advance(Graph& g,const Site& s)
{
    const auto d=s.d;
    Target sky[Samples];
    Sky(sky,s);
    Point heading[Axes]{};
    const double initial=G::Tau*d(39);
    for (unsigned i=0;i<Axes;++i)
    {
        auto& a=g.Arms[i].Main;
        a.Bud=100+i;a.Parent=12+i;a.P[0]=g.Shaft.P[a.Parent];
        a.Bearing=initial+2.39996323*i+.27*d.Signed(a.Bud,1);
        const auto dir=G::Ray(a.Bearing);
        a.Light=G::Clip(.53+.18*s.sun+.37*G::Dot(s.gap,dir)+.078*i-.48*s.shade);
        // Lower axes can die in shade or break. No invisible live children.
        a.Lost=i<5 && d(a.Bud,2)<.035+.42*(1.-a.Light)*s.shade+.12*s.exposure*s.age;
        g.Retired+=unsigned(a.Lost);
        a.Reach=a.Lost ? 16.+27.*d(a.Bud,3) :
            (171.+117.*d(a.Bud,3))*(.67+.43*a.Light)*(1.-.28*i/7.);
        heading[i]=G::Unit(dir+G::Up*(.16+.13*i+.24*d.Signed(a.Bud,4)));
    }
    // Each available sky target belongs to one tip. Retire sites close to
    // an existing node, and resolve equidistance in permanent bud order.
    for (unsigned k=0;k<Nodes;++k)
    {
        Point sum[Axes]{};
        for (auto& t:sky)
        {
            if (t.Used) continue;
            double nearest=275.*275.;
            unsigned owner=Axes;
            for (unsigned i=0;i<Axes;++i)
            {
                const auto& a=g.Arms[i].Main;
                if (a.Lost) continue;
                const auto delta=t.P-a.P[k];
                const double r2=G::Dot(delta,delta);
                if (r2<nearest) {owner=i;nearest=r2;}
            }
            if (owner==Axes) continue;
            if (nearest<49.*49.) {t.Used=true;++g.Consumed;continue;}
            auto& b=g.Arms[owner];
            sum[owner]=sum[owner]+G::Unit(t.P-b.Main.P[k])*t.Light;
            ++b.Votes;
        }
        for (unsigned i=0;i<Axes;++i)
        {
            auto& a=g.Arms[i].Main;
            const auto axial=G::Ray(a.Bearing);
            if (!a.Lost)
            {
                const double turn=.21*d.Signed(a.Bud,10+k);
                const auto bias=G::Ray(a.Bearing+turn)*.31+s.gap*(.17*a.Light)+s.lee*(.11*s.exposure);
                const double droop=.23*s.age*(1.-double(i)/7.)*k/3.;
                heading[i]=G::Unit(heading[i]*.86+G::Unit(sum[i])*(G::Dot(sum[i],sum[i])>1.e-9 ? .61 : 0.)+
                    bias+G::Up*(.12+.27*i/7.-droop));
            }
            const auto step=a.Lost ? G::Unit(axial+G::Up*.22) : heading[i];
            a.P[k+1]=Inside(a.P[k],a.P[k]+step*(.25*a.Reach));
        }
    }
}

inline void Buds(Graph& g,const Site& s)
{
    for (unsigned i=0;i<Axes;++i)
    {
        auto& group=g.Arms[i];
        const auto& a=group.Main;
        const double vigour=G::Clip(.61*a.Light+.39*std::min(1.,group.Votes/24.));
        group.Radius=(5.2-.37*i)*(.79+.39*vigour);
        if (a.Lost) continue;
        for (unsigned j=0;j<Nodes;++j)
        {
            auto& b=group.Twig[j];
            b.Bud=200+8*i+j;b.Parent=a.Bud;
            const double sign=(j%2) ? 1. : -1.;
            b.Bearing=a.Bearing+sign*(1.25-.11*j+.22*s.d.Signed(b.Bud,1));
            const auto side=G::Ray(b.Bearing);
            b.Light=G::Clip(.37+.42*vigour+.28*G::Dot(s.gap,side)+.067*j-.25*s.shade);
            const bool elongate=j==3 || s.d(b.Bud,2)<.14+.79*b.Light;
            if (elongate) group.LongMask|=1u<<j;
            else ++g.Spurs;
            b.Reach=elongate ? 62.+56.*s.d(b.Bud,3) : 12.+16.*s.d(b.Bud,3);
            b.P[0]=a.P[j+1];
            const double drift=.19+.69*b.Light-.44*s.age-.13*j;
            for (unsigned k=1;k<=4;++k)
            {
                const double t=.25*k;
                const auto lift=G::Up*(t*drift+.19*std::sin(3.14159265*t)-.22*t*t*s.age);
                const auto vector=side*t+s.gap*(.31*t*t)+lift+G::Ray(a.Bearing)*(.26*t);
                b.P[k]=Inside(b.P[0],b.P[0]+vector*b.Reach);
            }
        }
    }
}
}

inline Graph Grow(const Plan& p)
{
    Graph g{};
    if (Valid(p))
    {
        const auto site=Detail::Relative(p);
        Detail::Bole(g,site);
        Detail::Advance(g,site);
        Detail::Buds(g,site);
    }
    return g;
}
}
