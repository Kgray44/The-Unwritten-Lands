#pragma once
#include "GrowthHistory.h"

// Optional sister of the A68 paper birch. Reuse accepted ground, release
// history, tree key, material, wind, occupied rings and four tier budgets.
// Never use a rendered view to choose a branch or a growth opportunity.
namespace Verdant::Arbor::BirchSkirt
{
inline constexpr unsigned Revision=6901;
inline constexpr unsigned Sheltered=6902;
namespace H=GrowthHistory;
namespace B=BirchModel;
namespace T=TreeModel;
namespace G=T::Growth;

inline B::Graph Grow(const B::Plan& p)
{
    // A vacant lower station stays vacant. Only a younger shoot can become
    // a replacement leader. Lift first, then arc down under the older flush.
    return H::Detail::Compete(p,3,[](B::Graph& tree,const H::Detail::Season& s,unsigned replacement)
    {
        for (unsigned j=0;j<4;++j)
        {
            auto& a=tree.Arms[j].Main;
            if (a.Lost || j==replacement) continue;
            const auto dir=G::Ray(a.Bearing);
            const double access=G::Clip(.36+.46*s.Release+.37*G::Dot(dir,s.Gap)-.36*s.Shade);
            const double low=.25*(4-j);
            for (unsigned k=1;k<=4;++k)
            {
                const double t=.25*k;
                const double drop=t*t*(24.+50.*access+33.*s.Age);
                auto q=a.P[k]+dir*(low*39.*access*t)+G::Up*(low*(20.*t*(1.-t)-drop));
                q.Z=std::max(327.,q.Z);
                a.P[k]=H::Detail::LimitXY(q,352.);
            }
        }
    });
}

namespace Detail
{
using T::Point;
struct Fan
{
    B::Detail::Writer& Art;
    const H::Detail::Season& Site;
    bool Shorten;

    void Fold(Point p,Point q,double width,double angle,double f,Point tint,unsigned id)
    {
        const auto d=Art.d;
        if (Art.l>=2)
        {
            Art.Flush(p,q,width,angle,f,f+.25,tint,id);
            return;
        }
        // The two old cross sections roll independently about the rib.
        // No extra planes. Preserve tip pigment, flex and the attached blade.
        const auto axis=G::Unit(q-p);
        const auto x=G::Unit(G::Cross(axis,std::abs(axis.Z)>.98 ? Point{1.,0.,0.} : G::Up));
        const auto side=x*std::cos(angle)+G::Cross(axis,x)*std::sin(angle);
        const auto normal=G::Cross(side,axis);
        const double sign=(id%2) ? 1. : -1.;
        const auto bow=(G::Up*(.22+.21*d(id,46))+side*(.32*d(id,47)-.16))*width;
        const double roll=sign*(.45+.53*d(id,45));
        auto& w=Art.w;
        const unsigned start=w.Start();
        Art.Put(p,normal,side,6.5,0.,tint*.65,f);
        const unsigned edges=Art.l ? 1u : 2u;
        for (unsigned j=0;j<2;++j)
        {
            const double t=j ? .74 : .22;
            const double turn=(t-.5)*roll;
            const auto across=side*std::cos(turn)+normal*std::sin(turn);
            const auto tangent=G::Unit((q-p)+bow*(4.-8.*t));
            const auto facing=G::Unit(G::Cross(across,tangent));
            const auto centre=G::Mix(p,q,t)+bow*(4.*t*(1.-t));
            const unsigned row=w.Start();
            for (int k=-1;k<=1;k+=Art.l ? 2 : 1)
            {
                const double shift=k*width*(.84+.24*d(id,10+3*j+unsigned(k+1)));
                const auto point=centre+across*shift-normal*(Art.l ? 0. : .28*std::abs(shift));
                Art.Put(point,facing+across*(.33*k),across,6.5+.405*k,t,
                        tint*(.79+.28*t+.04*k),f+.25*t);
            }
            if (j) w.Join(row-edges-1,row,edges);
            else for (unsigned k=0;k<edges;++k) w.Face(start,row+k,row+k+1);
        }
        const auto tip=w.Start();
        Art.Put(q,normal,side,6.5,1.,tint*1.13,f+.25);
        for (unsigned k=tip-edges-1;k+1<tip;++k) w.Face(k,tip,k+1);
        if (!Art.l)
        {
            const auto v=G::Unit(axis*.74+side*(.84*sign)+normal*(.21*d.Signed(id,20)));
            Art.Blade(q,v,G::Unit(G::Cross(v,normal)),5.2+3.7*d(id,22),f+.25,tint);
        }
    }

    void Shoot(const T::Limb& b,double f,bool elongate)
    {
        const auto d=Art.d;
        const unsigned l=Art.l;
        const auto tint=Art.Leaf*((.75+.44*b.Light)*(.91+.14*d(b.Bud,77)));
        if (l<2) Art.Wood(b,elongate ? 1.23 : .84,f,false);
        else
        {
            const double axial=elongate ? (l==2 ? 8. : 19.) : 5.;
            Art.Flush(b.P[0],b.P[2],axial,.35,f,f+.12,tint,b.Bud);
            Art.Flush(b.P[2],b.P[4],axial,-.57,f+.12,f+.24,tint,b.Bud+512);
        }
        const double access=G::Clip(.18+.49*b.Light+.46*Site.Release-.24*Site.Shade);
        for (unsigned i=1;i<=4;++i)
        {
            if ((!elongate && i!=4) || (l==2 && i%2) || (l==3 && i!=4)) continue;
            const auto p=b.P[i];
            const unsigned id=1024+b.Bud*8+i;
            const double sign=(i%2) ? 1. : -1.;
            const double a=b.Bearing+sign*(.79+.53*d(id,2));
            const double low=G::Clip((845.-p.Z)/390.);
            const double length=(elongate ? 57. : 30.)*(.86+.38*d(id,3))*
                (1.+(elongate ? .17 : .09)+.25*access+.09*d(id,41))*
                (Shorten ? .665+.302*low+.067*access : 1.);
            const double sag=.05+.14*d(id,42)+low*(.42+.40*Site.Age+.26*d(id,43));
            const auto limb=G::Ray(a)+G::Up*(.43*b.Light-.31+.42*d.Signed(id,4)-sag)+Site.Gap*(access*.14);
            const double width=(6.4+.193*length)*(l==3 ? 2.22 : l==2 ? 1.62 : l==1 ? 1.14 : 1.);
            const double twist=sign*(.37+.88*d(id,5))*(.86+.16*d(id,44));
            Fold(p,B::Detail::Inside(p,p+limb*length),width,twist,f+.06*i,tint,id);
        }
    }
};
}

inline bool Build(const B::Plan& p,unsigned lod,T::Mesh& m,unsigned revision)
{
    m.Id=m.Key=0;
    m.Vertices.clear();m.Indices.clear();
    if ((revision!=Revision && revision!=Sheltered) || !B::Valid(p) || lod>=4) return false;
    m.Vertices.reserve(T::MaxVertices[lod]);
    m.Indices.reserve(T::MaxIndices[lod]);
    G::Writer w{m,lod,{p.Key}};
    B::Detail::Writer writer{w,B::Detail::Lineage(p),lod};
    const auto season=H::Detail::Read(p);
    Detail::Fan fan{writer,season,revision==Sheltered};
    writer.PaintWith(BirchSkirt::Grow(p),fan);
    if (w.Failed)
    {
        m.Vertices.clear();m.Indices.clear();
        return false;
    }
    m.Id=p.Id;m.Key=p.Key;m.Lod=lod;
    return true;
}
}
