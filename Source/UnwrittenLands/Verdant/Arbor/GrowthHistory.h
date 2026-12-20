#pragma once
#include "TreeGeometry.h"
#include "MapleGeometry.h"
#include "BirchGeometry.h"

// A68. Reconstruct one growth history from a sealed pre-contest plan.
// A separate Trio ecology selects this whole display. Same proxy, seats,
// wind bindings and bounds. Never evaluate this per frame or after packing.
namespace Verdant::Arbor::GrowthHistory
{
inline constexpr unsigned Revision=6801;
namespace T=TreeModel;
namespace G=T::Growth;
namespace M=MapleModel;
namespace B=BirchModel;

namespace Detail
{
using T::Point;
struct Season
{
    G::Draw D;
    Point Gap,Lee,Early,Check;
    double Age,Shade,Exposure,Release,Damage;
};

template<class Plan>
inline Season Read(const Plan& p)
{
    const G::Draw d{T::Seed::Mix(p.Id^(std::uint64_t(Revision)<<32)^p.Form)};
    const auto q=[&](unsigned k){return .0001*p.Traits[k];};
    const auto east=G::Ray(-p.Traits[1]*G::Tau/3600.);
    const auto local=[&](unsigned k){return east*q(k)+G::Cross(G::Up,east)*q(k+1);};
    const auto gap=local(8);
    const double energy=G::Clip(.13+.48*q(5)+.57*std::hypot(gap.X,gap.Y)-.28*q(6));
    const double hazard=G::Clip(.04+q(3)*(.09+.29*q(2)+.15*q(6))+.08*(1.-q(7)));
    // A historic set and a later check have their own bearings. Current
    // slope, prevailing wind and sky opening are not interchangeable.
    const auto early=G::Ray(G::Tau*d(1));
    const auto check=G::Ray(G::Tau*d(1)+1.25+3.78*d(2));
    return {d,gap,local(10),early,check,q(3),q(6),q(2),energy,d(3)<hazard ? .55+.45*d(4) : 0.};
}

// A short annual sequence in the horizontal slope of the stem. Young
// wood seeks the newly available sky. A deflected leader retains some
// of the old direction, then turns back towards vertical. Damp changes
// in curvature instead of displacing every ring by the same angle.
inline void Extend(T::Axis& axis,unsigned first,const Season& s,unsigned form)
{
    const bool spruce=form==101,birch=form==302;
    const double sensitivity=spruce ? .67 : birch ? 1.12 : 1.;
    const double strength=spruce ? .56 : birch ? .41 : .46;
    const double event=.24+.28*s.D(5);
    const double old=(.11+.28*s.Age+.14*s.Shade)*(.64+.65*s.D(6));
    const double cap=spruce ? 103. : birch ? 155. : 92.;
    const auto root=axis.P[first-1];
    const double span=axis.P[axis.Count-1].Z-root.Z;
    Point pos{},tilt{},change{};
    for (unsigned i=first;i<axis.Count;++i)
    {
        auto& point=axis.P[i];
        const double h=(point.Z-root.Z)/span;
        const double dz=point.Z-axis.P[i-1].Z;
        const double release=G::Ease((h-event+.14)/.47);
        const double check=s.Damage*G::Clip(1.-std::abs(h-event)/.29);
        const auto recent=s.Gap*(.52*s.Release)+s.Lee*(.18*s.Exposure);
        const auto want=s.Early*(old*(1.-.88*release))+recent*release+
                        s.Check*(.87*check+.095*s.D.Signed(i,7));
        const auto drive=want*sensitivity-tilt*strength-change*.31;
        change=drive*std::min(.85,dz/101.);
        tilt=tilt+change;
        pos=pos+tilt*dz;
        // Continuous limit inside the original all-tier stem space.
        const double r=std::hypot(pos.X,pos.Y);
        const auto travel=pos*(cap/std::hypot(cap,r));
        const auto previous=point-Point{root.X,root.Y,point.Z};
        const auto xy=previous*.23+travel*.94;
        point={root.X+xy.X,root.Y+xy.Y,point.Z};
        axis.Radius[i]*=1.+.14*check-.055*release*s.Shade;
    }
}

inline Point LimitXY(Point p,double radius)
{
    const double r=std::hypot(p.X,p.Y);
    if (r>radius){p.X*=radius/r;p.Y*=radius/r;}
    return p;
}

// The replacement starts at the surviving branch collar. Keep its first
// lateral reach, then bend progressively upwards. A torn neighbour leaves
// a dry stub in its original slot. No unbudgeted new tubes or leaf layers.
inline void Successor(T::Limb& limb,const Season& s,double top,double radius)
{
    const auto base=limb.P[0];
    const auto reach=G::Ray(limb.Bearing);
    const double available=std::max(0.,top-base.Z);
    const double rise=available*(.57+.18*s.Release+.14*s.Damage);
    const double lead=66.+45.*s.D(limb.Bud,20);
    for (unsigned j=1;j<=4;++j)
    {
        const double t=.25*j;
        const auto delta=reach*(lead*t*(2.-t))+s.Gap*(36.*t*t)+
                         s.Check*(23.*t*(1.-t))+G::Up*(rise*t*(.38+.62*t));
        limb.P[j]=LimitXY(base+delta,radius);
    }
    limb.Reach=lead;
    limb.Light=G::Clip(limb.Light+.22*s.Release);
}
}

inline T::Graph Grow(const T::Plan& p)
{
    T::Graph g{};
    if (!T::Valid(p)) return g;
    g=T::Grow(p);
    const auto s=Detail::Read(p);
    // The previous spruce ring at 430 cm is still inside the capsule
    // tip (432.5). Keep its next neighbour fixed for the whole interval.
    if (!(g.Snapped && g.Fork==11)) Detail::Extend(g.Stem,12,s,101);
    if (g.Fork)
    {
        const auto base=g.Stem.P[g.Fork];
        const auto delta=base-g.Relay.P[0];
        const double span=g.Relay.P[g.Relay.Count-1].Z-base.Z;
        g.Relay.P[0]=base;
        for (unsigned i=1;i<g.Relay.Count;++i)
        {
            auto& q=g.Relay.P[i];
            const double t=(q.Z-base.Z)/span;
            // A genuine snapped top releases the side axis. A surviving
            // neighbour keeps a wider fork instead of following that axis.
            const auto release=(s.Gap*(37.*s.Release)+s.Check*(19.*s.Damage))*t;
            q=Detail::LimitXY(q+delta+release*(g.Snapped ? t : 1.-t),181.);
        }
    }
    for (unsigned i=0;i<g.Count;++i)
    {
        auto& a=g.Arms[i];
        const auto base=G::Station(a.Parent ? g.Relay : g.Stem,a.P[0].Z);
        const auto delta=base-a.P[0];
        const auto facing=G::Ray(a.Bearing);
        const double free=G::Dot(facing,s.Gap);
        const double shaded=G::Clip(-free)*s.Shade;
        const double light=G::Clip(free)*s.Release;
        a.P[0]=base;
        for (unsigned j=1;j<=4;++j)
        {
            const double t=.25*j;
            const double length=a.Lost ? 0. : a.Reach*t*t;
            a.P[j]=a.P[j]+delta+facing*(length*(.15*light-.33*shaded));
        }
        if (!a.Lost) a.Reach*=1.+.15*light-.33*shaded;
    }
    return g;
}

inline M::Graph Grow(const M::Plan& p)
{
    M::Graph g{};
    if (!M::Valid(p)) return g;
    g=M::Grow(p);
    const auto s=Detail::Read(p);
    Detail::Extend(g.Trunk,12,s,p.Form);
    const auto& limit=*M::Find(p.Form);
    const auto d=M::Detail::Lineage(p);
    // An opposite pair below the top can release a codominant stem.
    // Never promote a torn member. Preserve the oldest horizontal arms.
    double best=-1.;
    unsigned successor=7;
    for (unsigned j=2;j<6;++j)
    {
        const auto& f=g.Forks[j];
        const double rank=f.Shaft.Light+.31*G::Dot(G::Ray(f.Shaft.Bearing),s.Gap)+
            .33*s.D(j,15)+.31*g.Forks[j^1u].Torn;
        if (!f.Torn && rank>best){best=rank;successor=j;}
    }
    const bool fork=s.Damage>0. || s.D(12)<.24+.43*s.Age+.21*s.Shade;
    g.Lost=0;
    for (unsigned j=0;j<7;++j)
    {
        auto& f=g.Forks[j];
        auto& a=f.Shaft;
        const auto parent=g.Trunk.P[a.Parent];
        const auto move=parent-a.P[0];
        a.P[0]=parent;
        const bool injured=s.Damage>0. && j==(successor^1u) && j<6;
        if (injured) f.Torn=true;
        if (fork && j==successor)
        {
            Detail::Successor(a,s,limit.HeightM*100.-89.,limit.CrownM*100.-74.);
            f.Radius*=1.29;
        }
        else
        {
            const double light=G::Dot(G::Ray(a.Bearing),s.Gap);
            const double length=injured ? .28 : 1.-.23*G::Clip(-light)*s.Shade;
            for (unsigned k=1;k<=4;++k)
            {
                const double t=.25*k;
                auto q=G::Mix(parent,a.P[k]+move,length);
                if (!injured && j<2)
                    q.Z-=t*t*(32.+61.*s.Age)*(.38+.62*s.Release);
                a.P[k]=M::Detail::Contain(q,limit);
            }
            a.Reach*=length;
        }
        // Re-seat all opposing daughter pairs after the parent move.
        M::Detail::Buds(g,j,limit,d,s.Age,s.Exposure);
    }
    return g;
}

namespace Detail
{
template<class Shape>
inline B::Graph Compete(const B::Plan& p,unsigned first,const Shape& finish)
{
    B::Graph g{};
    if (!B::Valid(p)) return g;
    const auto s=Detail::Read(p);
    const auto site=B::Detail::Relative(p);
    B::Detail::Bole(g,site);
    Detail::Extend(g.Shaft,12,s,302);
    // The shifted growing tips must compete again for the same sky samples.
    B::Detail::Advance(g,site);
    unsigned successor=B::Axes;
    double best=-1.;
    for (unsigned j=first;j<=5;++j)
    {
        const auto& a=g.Arms[j];
        const double rank=a.Main.Light+.32*std::min(1.,a.Votes/18.)+.28*s.D(j,15);
        if (!a.Main.Lost && rank>best){successor=j;best=rank;}
    }
    const bool fork=successor<B::Axes && (s.Damage>0. || s.D(12)<.15+.39*s.Release+.20*s.Age);
    if (fork)
    {
        Detail::Successor(g.Arms[successor].Main,s,1280.,285.);
        auto& rival=g.Arms[successor-1].Main;
        if (s.Damage>0. && !rival.Lost)
        {
            rival.Lost=true;
            g.Arms[successor-1].Votes=0;
            ++g.Retired;
            rival.Reach=17.+18.*s.D(16);
            const auto stub=G::Unit(G::Ray(rival.Bearing)+G::Up*.31);
            for (unsigned k=1;k<=4;++k)
                rival.P[k]=rival.P[0]+stub*(.25*k*rival.Reach);
        }
    }
    finish(g,s,fork ? successor : B::Axes);
    B::Detail::Buds(g,site);
    if (fork) g.Arms[successor].Radius*=1.28;
    return g;
}
}

inline B::Graph Grow(const B::Plan& p)
{
    return Detail::Compete(p,1,[](B::Graph&,const Detail::Season&,unsigned){});
}

namespace Detail
{
inline bool Paint(const T::Plan& p,unsigned level,T::Mesh& m)
{
    return G::Emit(GrowthHistory::Grow(p),p,level,m);
}
inline bool Paint(const M::Plan& p,unsigned level,T::Mesh& m)
{
    G::Writer w{m,level,{p.Key}};
    M::Detail::Painter art{w,*M::Find(p.Form),M::Detail::Lineage(p),level};
    art.DrawTree(GrowthHistory::Grow(p));
    return !w.Failed;
}
inline bool Paint(const B::Plan& p,unsigned level,T::Mesh& m)
{
    G::Writer w{m,level,{p.Key}};
    B::Detail::Writer art{w,B::Detail::Lineage(p),level};
    art.Paint(GrowthHistory::Grow(p));
    return !w.Failed;
}
}

template<class Plan>
inline bool Build(const Plan& p,unsigned level,T::Mesh& m)
{
    m.Id=m.Key=0;
    m.Vertices.clear();m.Indices.clear();
    if (level>=4 || !Valid(p)) return false;
    m.Vertices.reserve(T::MaxVertices[level]);
    m.Indices.reserve(T::MaxIndices[level]);
    if (!Detail::Paint(p,level,m))
    {
        m.Vertices.clear();m.Indices.clear();
        return false;
    }
    m.Id=p.Id;m.Key=p.Key;m.Lod=level;
    return true;
}
}
