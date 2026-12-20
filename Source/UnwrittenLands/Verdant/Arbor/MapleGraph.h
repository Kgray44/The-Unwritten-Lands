#pragma once
#include "MapleModel.h"
#include "TreeGraph.h"

// All station coordinates are local cm, before uniform scale and yaw.
// Occupied axes, old scars and the recent release are properties of the
// individual. Refinement reads the graph and cannot affect bud survival.
namespace Verdant::Arbor::MapleModel
{
namespace T=TreeModel;
namespace G=T::Growth;
struct Scaffold
{
    T::Limb Shaft{};
    T::Limb Laterals[6]{};
    double Radius{};
    bool Torn{};
};
struct Graph
{
    T::Axis Trunk{};
    T::Foot Roots[7]{};
    Scaffold Forks[7]{};
    T::Limb Scar{};
    double OldLight{},NewLight{},Release{},Shade{};
    unsigned Lost{};
};

namespace Detail
{
using T::Point;
inline G::Draw Lineage(const Plan& p)
{
    // Never reseed the old bole, scar or opposite-pair sequence when
    // measuring the same tree before and after a neighbouring gap opens.
    return {T::Seed::Mix(p.Id^(std::uint64_t(Revision)<<32)^p.Form)};
}
inline Point Contain(Point p,const Profile& limits)
{
    const double radius=std::hypot(p.X,p.Y);
    const double max=limits.CrownM*100.-50.;
    const double edge=.79*max;
    if (radius>edge)
    {
        const double s=(edge+(max-edge)*(radius-edge)/(max+radius-2.*edge))/radius;
        p.X*=s;p.Y*=s;
    }
    const double high=limits.HeightM*100.-9.;
    if (p.Z>high-54.) p.Z=high-2916./(108.+p.Z-high);
    const double low=limits.ClearanceM*100.+10.;
    if (p.Z<low+32.) p.Z=low+1024./(64.+low-p.Z);
    return p;
}

// Allocate a branch pair at each opposite node. A shaded bud may be
// shed while its opposite survives, leaving a stub, independent of LOD.
inline void Buds(Graph& g,unsigned branch,const Profile& limits,G::Draw d,double age,double stress)
{
    auto& group=g.Forks[branch];
    const auto& a=group.Shaft;
    for (unsigned j=0;j<6;++j)
    {
        auto& b=group.Laterals[j];
        const unsigned pair=j/2;
        const double side=(j%2) ? 1. : -1.;
        const unsigned id=256+16*branch+j;
        const double turn=.38*d.Signed(id,6)+.29*std::sin(g.NewLight-a.Bearing);
        const double theta=a.Bearing+turn+side*(1.33-.18*pair)+.27*(pair%2);
        const double opening=std::cos(theta-g.NewLight);
        const double sun=G::Clip(.63+.23*opening*g.Release+.17*pair-.38*g.Shade+.13*d.Signed(id,2));
        const Point base=a.P[pair+2];
        const double shade=G::Clip(g.Shade*(1.-sun)-.17*pair);
        const double fracture=.02+.07*stress*age;
        b.Lost=(group.Torn && pair==2) || ((pair<2 || (j%2)) &&
            d(id,10)<.53*shade+fracture);
        g.Lost+=unsigned(b.Lost);
        b.Bud=id;b.Parent=branch;b.Light=sun;b.Bearing=theta;
        const double len=b.Lost ? 9.+21.*d(id,3) :
            (72.+51.*d(id,3)+.12*a.Reach)*(.74+.48*sun);
        b.Reach=len;
        const Point lift=G::Up*(len*(b.Lost ? .12 : .18+.44*sun-.16*pair+.31*d.Signed(id,4)));
        const Point target=G::Ray(g.NewLight)*(.24*len*g.Release*sun);
        b.P[0]=base;
        for (unsigned k=1;k<=4;++k)
        {
            const double t=.25*k;
            const double arch=.48*std::sin(3.14159265*t)*len;
            const Point dir=G::Ray(theta+t*.25*d.Signed(id,8));
            b.P[k]=Contain(base+dir*(len*t)+lift*t+target*(t*t)+G::Up*(arch*(.25-.61*age)),limits);
        }
    }
}

inline void Structure(Graph& g,const Plan& plan)
{
    const auto d=Lineage(plan);
    const auto& limits=*Find(plan.Form);
    const auto q=[&](unsigned k){return .0001*plan.Traits[k];};
    const double age=q(3),exposure=q(2),solar=q(5),water=q(7);
    const bool reach=plan.Form==203;
    const Point east=G::Ray(-plan.Traits[1]*G::Tau/3600.);
    const Point north=G::Cross(G::Up,east);
    const Point gap=east*q(8)+north*q(9),lee=east*q(10)+north*q(11);
    const Point slope=east*q(12)+north*q(13);
    const Point seed=G::Ray(G::Tau*d(11));
    const Point free=seed*.28+gap*.97+lee*(.39*exposure);
    g.OldLight=G::Tau*d(1);
    g.NewLight=std::atan2(free.Y,free.X);
    g.Shade=q(6);
    g.Release=G::Clip(.18+.33*solar+.66*std::hypot(gap.X,gap.Y)-.25*g.Shade);
    const Point old=G::Ray(g.OldLight),opening=G::Ray(g.NewLight);
    const Point origin{4.,-2.,0.};
    // Lower bark and actual grip line stay on the accepted stock shaft.
    // Historical sweep and the transition to the current gap start above it.
    const double fork=456.+66.*d(2)+(reach ? 0. : 54.)+23.*g.Shade;
    auto& stem=g.Trunk;
    for (double z:{-58.,0.,16.,32.,56.,80.,104.,128.,180.,288.,374.,435.})
    {
        const double t=G::Ease((z-128.)/307.);
        const double flare=G::Clip(1.-std::max(0.,z)/56.);
        stem.Add(origin+G::Up*z+old*(2.6*t),16.+14.*flare*flare-2.8*t);
    }
    for (unsigned i=0;i<4;++i)
    {
        const double z=fork+i*(39.+5.*d(4))+(i==3 ? 27. : 0.);
        const double t=(z-435.)/252.;
        const auto p=origin+G::Up*z+old*(2.6+24.*t)+seed*(13.*t*std::sin(5.*t));
        stem.Add(p,12.7-2.17*i);
    }

    T::Graph feet{};
    G::Roots(feet,d,slope,lee,exposure);
    for (unsigned j=0;j<7;++j)
    {
        auto& a=g.Roots[j];
        a=feet.Roots[j];
        a.Width*=.94;
        for (unsigned k=1;k<=4;++k)
        {
            auto& p=a.P[k];
            p.X*=.86;p.Y*=.86;
            p.Z+=k==4 ? 0. : .34*G::Dot(p,slope);
        }
        a.P[4].Z=-.56*std::hypot(a.P[4].X,a.P[4].Y)-2.;
    }
    auto& scar=g.Scar;
    scar.Lost=true;scar.Bud=105;
    scar.Bearing=g.OldLight+2.49+.39*d.Signed(16);
    for (unsigned j=0;j<=4;++j)
        scar.P[j]=stem.P[10]+G::Ray(scar.Bearing)*(5.3*j)+G::Up*(2.5*j);

    for (unsigned i=0;i<7;++i)
    {
        auto& r=g.Forks[i];
        auto& a=r.Shaft;
        const unsigned pair=i/2;
        const unsigned id=96+i;
        const double angle=g.OldLight+pair*1.570796327+(i%2)*3.141592654+
            .22*d.Signed(id,1)+.36*pair;
        const double towards=std::cos(angle-g.NewLight);
        const double history=std::cos(angle-g.OldLight);
        const double sun=G::Clip(.57+.19*history+.28*g.Release*towards+.16*d.Signed(id,2));
        const double vitality=.71+.37*sun+.10*water;
        const Point base=stem.P[12+pair];
        const double span=(reach ? 236. : 174.)*(1.-.115*pair)*vitality;
        double rise=(limits.HeightM*100.-base.Z-107.)*(.48+.125*pair+.19*sun+.12*d.Signed(id,4));
        // A retained, older side arm below the dominant fork. It turns
        // outward and hangs over the edge rather than following the sky.
        if (pair==0) rise=(reach ? 25. : 61.)+58.*sun-54.*age;
        r.Torn=i<5 && d(id,7)<.025+.11*age*exposure;
        if (r.Torn) rise*=.58;
        r.Radius=(7.2-.78*pair)*(.87+.22*sun);
        a.Light=sun;a.Bud=id;a.Reach=span;a.Parent=12+pair;
        a.Bearing=angle+.32*std::sin(g.NewLight-angle)*g.Release;
        a.P[0]=base;
        for (unsigned k=1;k<=4;++k)
        {
            const double t=.25*k;
            const Point dir=G::Ray(angle+t*(a.Bearing-angle)+.17*d.Signed(id,8)*std::sin(3.14*t));
            const Point extension=opening*(56.*g.Release*t*t)+lee*(23.*t*t*exposure);
            const double sag=std::sin(3.14159265*t)*(pair==0 ? -36.*age : 22.+18.*sun);
            a.P[k]=Contain(base+dir*(span*t)+extension+G::Up*(rise*t+sag),limits);
        }
        Buds(g,i,limits,d,age,exposure);
    }
}
}

inline Graph Grow(const Plan& p)
{
    Graph g{};
    if (Valid(p)) Detail::Structure(g,p);
    return g;
}
}
