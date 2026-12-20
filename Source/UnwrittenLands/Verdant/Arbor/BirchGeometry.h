#pragma once
#include "BirchGraph.h"
#include "TreeGeometry.h"

namespace Verdant::Arbor::BirchModel
{
namespace Detail
{
// All active node centres are inside the identity part of this map.
// Roll off only outer bark, leaf margins and terminal twigs. The response
// retains at least .50 m horizontal and .09 m vertical wind allowance.
inline Point Margin(Point p)
{
    const double r=std::hypot(p.X,p.Y);
    if (r>354.)
    {
        const double shrink=(374.-400./(r-334.))/r;
        p.X*=shrink;p.Y*=shrink;
    }
    if (p.Z>1360.) p.Z=1401.-1681./(p.Z-1319.);
    if (p.Z<270.) p.Z=245.+625./(295.-p.Z);
    return p;
}
struct Writer
{
    G::Writer& w;
    G::Draw d;
    unsigned l;
    inline static constexpr Point Young{.141,.083,.042},Paper{.458,.396,.318};
    inline static constexpr Point Leaf{.076,.155,.029};
    void Put(Point p,Point n,Point t,double u,double v,Point c,double flex)
    {
        if (w.Start()>=T::MaxVertices[l]) {w.Failed=true;return;}
        p=Margin(p);n=G::Unit(n);t=G::Unit(t-n*G::Dot(t,n));
        w.M.Vertices.push_back({float(p.X),float(p.Y),float(p.Z),float(n.X),float(n.Y),float(n.Z),
            float(t.X),float(t.Y),float(t.Z),float(u),float(v),float(c.X),float(c.Y),float(c.Z),float(flex)});
    }
    void Wood(const T::Limb& a,double radius,double flex,bool primary)
    {
        const unsigned sides=primary ? (l==0 ? 8u : l==1 ? 5u : 3u) : (l==0 ? 4u : 3u);
        auto binormal=G::Unit(G::Cross(a.P[1]-a.P[0],G::Up));
        unsigned prev=0;
        double dist=0.;
        for (unsigned j=0;j<5;++j)
        {
            const double t=.25*j;
            const auto delta=a.P[j]-a.P[j ? j-1 : 0];
            dist+=std::sqrt(G::Dot(delta,delta));
            const auto axis=G::Unit(a.P[std::min(j+1,4u)]-a.P[j ? j-1 : 0]);
            const auto top=G::Unit(G::Cross(axis,binormal));
            binormal=G::Cross(top,axis);
            const auto start=w.Start();
            for (unsigned k=0;k<=sides;++k)
            {
                const auto s=G::Tau*(k%sides)/sides;
                const auto n=binormal*std::cos(s)+top*std::sin(s);
                const double compression=1.+.14*std::max(0.,n.Z)*std::sin(3.14*t);
                const double r=radius*(1.-(a.Lost ? .54 : .91)*t)*compression*(j ? 1. : 1.27);
                const double tear=a.Lost && j==4 ? .37*r*d.Signed(a.Bud,70+k%sides) : 0.;
                const auto bark=primary ? G::Mix(Paper,Young,.18+.74*t) : Young;
                Put(a.P[j]+n*r+axis*tear,n,G::Cross(axis,n),(primary ? 0. : 2.)+double(k)/sides,
                    dist*.01,bark*(1.+.06*std::cos(s)),flex+t*(primary ? .20 : .24));
            }
            if (j) w.Join(prev,start,sides);
            prev=start;
        }
        if (a.Lost)
        {
            const auto cap=w.Start();
            Put(a.P[4],a.P[4]-a.P[3],binormal,2.5,.04,G::Heart,.20);
            for (unsigned j=0;j<sides;++j) w.Face(prev+j,cap,prev+j+1);
        }
    }

    // Alternate simple, toothed blades. Pin both petiole ends to actual
    // vertices, including matching flex at the material seam.
    void Blade(Point p,Point along,Point side,double size,double f,Point tint)
    {
        const auto n=G::Unit(G::Cross(side,along));
        const auto base=p+along*(.38*size);
        const auto stem=w.Start();
        Put(p,n,side,2.,0.,Young,f);
        Put(p+side*.118,n,side,3.,0.,Young,f);
        Put(base,n,side,2.5,.04,Young,f+.025);
        w.Face(stem,stem+2,stem+1);
        const auto c=w.Start();
        Put(base+along*(.43*size),n,side,10.5,.43,tint*.87,f+.06);
        constexpr double margin[][2]={{0.,0.},{.26,.06},{.38,.22},{.34,.26},
            {.405,.39},{.342,.43},{.359,.56},{.28,.57},{.286,.68},{.16,.74},
            {0.,1.},{-.18,.73},{-.29,.68},{-.28,.58},{-.37,.54},{-.339,.46},
            {-.39,.37},{-.33,.26},{-.36,.21},{-.25,.08}};
        for (const auto& xy:margin)
        {
            const auto x=xy[0],y=xy[1];
            Put(base+(along*y+side*x-n*(.23*std::abs(x)+.085*y*y))*size,
                n+side*(.55*x),side,10.5+x,y,tint*(.98+.11*y),f+.025+.076*y);
        }
        for (unsigned j=0;j<20;++j) w.Face(c,c+1+(j+1)%20,c+1+j);
    }
    void Flush(Point p,Point q,double width,double twist,double f,double end,Point tint,unsigned id)
    {
        const auto a=G::Unit(q-p);
        const auto x=G::Unit(G::Cross(a,std::abs(a.Z)>.98 ? Point{1.,0.,0.} : G::Up));
        const auto side=x*std::cos(twist)+G::Cross(a,x)*std::sin(twist);
        const auto n=G::Cross(side,a);
        const double u=l==3 ? 8.5 : 6.5;
        const auto start=w.Start();
        Put(p,n,side,u,0.,tint*.65,f);
        const unsigned rows=l<2 ? 2u : 1u,edges=l==0 ? 2u : 1u;
        for (unsigned j=0;j<rows;++j)
        {
            const double t=rows==1 ? .48 : j ? .74 : .22;
            const auto row=w.Start();
            for (int k=-1;k<=1;k+=l ? 2 : 1)
            {
                const double w1=k*width*(.84+.24*d(id,10+3*j+unsigned(k+1)));
                const auto v=G::Mix(p,q,t)+side*w1-n*(l ? 0. : .28*std::abs(w1));
                Put(v,n+side*(.33*k),side,u+.405*k,t,tint*(.79+.28*t+.04*k),f+(end-f)*t);
            }
            if (j) w.Join(row-edges-1,row,edges);
            else for (unsigned k=0;k<edges;++k) w.Face(start,row+k,row+k+1);
        }
        const auto tip=w.Start();
        Put(q,n,side,u,1.,tint*1.13,end);
        for (unsigned k=tip-edges-1;k+1<tip;++k) w.Face(k,tip,k+1);
        if (!l)
        {
            const double sign=(id%2) ? 1. : -1.;
            const auto v=G::Unit(a*.74+side*(.84*sign)+n*(.21*d.Signed(id,20)));
            Blade(q,v,G::Unit(G::Cross(v,n)),5.2+3.7*d(id,22),end,tint);
        }
    }
    void Shoot(const T::Limb& b,double f,bool longShoot)
    {
        const auto tint=Leaf*((.75+.44*b.Light)*(.91+.14*d(b.Bud,77)));
        if (l<2) Wood(b,longShoot ? 1.23 : .84,f,false);
        else
        {
            // Keep the actual P2 attachment, even at the farthest level.
            const double width=longShoot ? (l==2 ? 8. : 19.) : 5.;
            Flush(b.P[0],b.P[2],width,.35,f,f+.12,tint,b.Bud);
            Flush(b.P[2],b.P[4],width,-.57,f+.12,f+.24,tint,b.Bud+512);
        }
        for (unsigned i=1;i<=4;++i)
        {
            if (!longShoot && i!=4) continue;
            if ((l==2 && i%2) || (l==3 && i!=4)) continue;
            const unsigned id=1024+b.Bud*8+i;
            const double sign=(i%2) ? 1. : -1.;
            const double a=b.Bearing+sign*(.79+.53*d(id,2));
            const double length=(longShoot ? 57. : 30.)*(.86+.38*d(id,3));
            const auto limb=G::Ray(a)+G::Up*(.43*b.Light-.31+.42*d.Signed(id,4));
            const double hinge=f+.06*i;
            const double w1=(6.+.22*length)*(l==3 ? 2.22 : l==2 ? 1.62 : l==1 ? 1.14 : 1.);
            Flush(b.P[i],Inside(b.P[i],b.P[i]+limb*length),w1,sign*(.37+.88*d(id,5)),
                  hinge,hinge+.25,tint,id);
        }
    }
    void Paint(const Graph& g)
    {
        PaintWith(g,*this);
    }
    template<class Foliage>
    void PaintWith(const Graph& g,Foliage& foliage)
    {
        T::Graph temp{};
        temp.Past=G::Tau*d(7)+.5*G::Tau;
        // Spruce's shared lower shaft builder has an 11 m tip limiter.
        // End it at the shaft lock, then continue its last ring at the
        // true birch stations so upper forks stay on their parent.
        auto lower=g.Shaft;
        lower.Count=12;
        w.AxisWood(temp,lower,true);
        const unsigned n=w.Start()/lower.Count-1;
        unsigned prior=w.Start()-(n+1);
        for (unsigned i=lower.Count;i<g.Shaft.Count;++i)
        {
            const auto p=g.Shaft.P[i];
            const auto delta=g.Shaft.P[std::min(i+1,g.Shaft.Count-1)]-g.Shaft.P[i-1];
            const auto start=w.Start();
            for (unsigned j=0;j<=n;++j)
            {
                const double a=G::Tau*(j%n)/n;
                const auto r=G::Ray(a);
                const double width=g.Shaft.Radius[i]*(1.+.071*std::sin(3.*a+.011*p.Z));
                Put(p+r*width,r-G::Up*(G::Dot(r,delta)/delta.Z),G::Cross(G::Up,r),
                    double(j)/n,.01*(p.Z+72.),Paper,0.);
            }
            w.Join(prior,start,n);
            prior=start;
        }
        if (l<3) for (const auto& r:g.Roots) w.Buttress(r);
        for (auto& v:w.M.Vertices)
        {
            const double t=G::Ease((v.Z-10.)/143.);
            const auto c=G::Mix(T::Growth::Bark,Paper,t)*(.94+.09*v.NZ);
            v.R=float(c.X);v.G=float(c.Y);v.B=float(c.Z);
        }
        for (const auto& arm:g.Arms)
        {
            Wood(arm.Main,arm.Radius,0.,true);
            if (arm.Main.Lost) continue;
            for (unsigned j=0;j<Nodes;++j)
                foliage.Shoot(arm.Twig[j],.05*(j+1),(arm.LongMask&(1u<<j))!=0);
        }
    }
};
}

inline bool Build(const Plan& plan,unsigned lod,T::Mesh& m)
{
    m.Id=m.Key=0;
    m.Vertices.clear();m.Indices.clear();
    if (!Valid(plan) || lod>=4) return false;
    m.Vertices.reserve(T::MaxVertices[lod]);
    m.Indices.reserve(T::MaxIndices[lod]);
    G::Writer w{m,lod,{plan.Key}};
    Detail::Writer writer{w,Detail::Lineage(plan),lod};
    writer.Paint(Grow(plan));
    if (w.Failed)
    {
        m.Vertices.clear();m.Indices.clear();
        return false;
    }
    m.Id=plan.Id;m.Key=plan.Key;m.Lod=lod;
    return true;
}
}
