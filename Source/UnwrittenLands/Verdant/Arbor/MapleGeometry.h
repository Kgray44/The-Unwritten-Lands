#pragma once
#include "MapleGraph.h"
#include "TreeGeometry.h"

namespace Verdant::Arbor::MapleModel
{
namespace Detail
{
// Draw directly into the same interleaved section layout as the spruce.
// Preserve all forks and opposite-pair joints even on the distant proxy.
struct Painter
{
    G::Writer& W;
    const Profile& Limit;
    G::Draw Bud;
    unsigned L;
    static constexpr Point Rind{.118,.086,.061},Blush{.275,.130,.05};
    static constexpr Point Chlorophyll{.061,.131,.028};

    void Mark(Point p,Point n,Point t,double u,double v,Point pigment,double weight)
    {
        if (W.Start()>=T::MaxVertices[L]) {W.Failed=true;return;}
        const double r=std::hypot(p.X,p.Y),edge=100.*Limit.CrownM-50.;
        if (r>edge) {p.X*=edge/r;p.Y*=edge/r;}
        p.Z=std::clamp(p.Z,100.*Limit.ClearanceM+10.,100.*Limit.HeightM-9.);
        n=G::Unit(n);
        t=G::Unit(t-n*G::Dot(n,t));
        W.M.Vertices.push_back({float(p.X),float(p.Y),float(p.Z),float(n.X),float(n.Y),float(n.Z),
            float(t.X),float(t.Y),float(t.Z),float(u),float(v),float(pigment.X),
            float(pigment.Y),float(pigment.Z),float(weight)});
    }

    // Parallel-transported cross section. The asymmetric upper surface
    // thickens on loaded limbs. Retain a ragged heart at failed axes.
    void Tube(const T::Limb& axis,double radius,double start,double end,bool main,bool broken)
    {
        const unsigned n=main ? (L==0 ? 9u : L==1 ? 6u : 3u) : (L==0 ? 5u : 3u);
        Point side=G::Unit(G::Cross(G::Up,axis.P[1]-axis.P[0]));
        double length=0.;
        unsigned prev=0;
        for (unsigned i=0;i<5;++i)
        {
            const Point a=G::Unit(axis.P[std::min(i+1,4u)]-axis.P[i ? i-1 : 0]);
            const Point top=G::Unit(G::Cross(a,side));
            side=G::Cross(top,a);
            const double t=.25*i;
            const double w=radius*(1.-t*(broken ? .42 : main ? .77 : .90))*(i ? 1. : 1.31);
            if (i)
            {
                const auto delta=axis.P[i]-axis.P[i-1];
                length+=std::sqrt(G::Dot(delta,delta));
            }
            const unsigned row=W.Start();
            for (unsigned k=0;k<=n;++k)
            {
                const double s=G::Tau*(k%n)/n;
                const Point outward=side*std::cos(s)+top*std::sin(s);
                const double load=.14*std::max(0.,outward.Z)*std::sin(3.14*t);
                const Point p=axis.P[i]+outward*(w*(1.+load+.075*std::sin(3.*s+t)));
                const double tear=broken && i==4 ? .43*w*Bud.Signed(axis.Bud,91+k%n) : 0.;
                Mark(p+a*tear,outward,G::Cross(a,outward),(main ? 0. : 2.)+double(k)/n,
                     .01*length,Rind*(.88+.12*std::sin(s)+.21*load),start+(end-start)*t);
            }
            if (i) W.Join(prev,row,n);
            prev=row;
        }
        if (broken)
        {
            const unsigned cap=W.Start();
            const auto normal=G::Unit(axis.P[4]-axis.P[3]);
            Mark(axis.P[4],normal,side,main ? .5 : 2.5,.01*length+.09,Blush,end);
            for (unsigned k=0;k<n;++k) W.Face(prev+k,cap,prev+k+1);
        }
    }

    // Folded five-lobed individual leaf with a narrow petiole on its midrib.
    // A single boundary winds from the petiole out and back. The central
    // vertex lies inside every fan edge. Unit length is the blade radius.
    void Palmate(Point origin,Point along,Point right,Point color,double size,double f)
    {
        const auto normal=G::Unit(G::Cross(right,along));
        const auto base=origin+along*(size*.64);
        const auto centre=base+along*(.61*size);
        constexpr double rim[][2]={{0.,-.61},{.51,-.53},{.88,-.59},{.64,-.18},
            {1.04,.36},{.54,.29},{.55,.68},{.24,.52},{0.,1.15},{-.23,.56},
            {-.47,.71},{-.50,.28},{-.99,.39},{-.63,-.18},{-.84,-.56},{-.42,-.53}};
        const unsigned root=W.Start();
        Mark(origin-right*.071,normal,right,2.,0.,Rind,f);
        Mark(origin+right*.071,normal,right,3.,0.,Rind,f);
        Mark(base,normal,right,2.5,.045,Rind,f+.029);
        W.Face(root,root+2,root+1);
        const unsigned c=W.Start();
        Mark(centre,normal,right,10.5,.36,color*.88,f+.053);
        for (const auto& pair:rim)
        {
            const double x=pair[0],y=pair[1];
            const auto p=centre+(right*x+along*y-normal*(.25*std::abs(x)+.12*y*y))*size;
            Mark(p,normal+right*(.37*x),right,10.5+x*.46,(y+.61)/1.76,
                 color*(1.+.11*y),f+.029+.045*(y+.61));
        }
        for (unsigned i=0;i<16;++i) W.Face(c,c+1+(i+1)%16,c+1+i);
    }

    // Alternating tilted long and short shoots. UV 6.5 resolves the paired
    // changing lobes in MapleTissue. Never use full solid leaf fans at L0.
    void Flush(Point p,Point q,double roll,double width,double f,unsigned id,Point green,
               const Point* path=nullptr)
    {
        const Point a=G::Unit(q-p);
        const Point x=G::Unit(G::Cross(a,std::abs(a.Z)<.99 ? G::Up : Point{1.,0.,0.}));
        const Point right=x*std::cos(roll)+G::Cross(a,x)*std::sin(roll);
        const Point n=G::Cross(right,a);
        const bool fold=L<2;
        const unsigned edges=fold ? 2u : 1u;
        const double u=L==3 ? 8.5 : 6.5;
        const unsigned start=W.Start();
        Mark(p,n,right,u,0.,green*.65,f);
        for (unsigned j=0;j<2;++j)
        {
            const double t=j ? .78 : .24;
            const Point joint=path ? path[j ? 3 : 1] : G::Mix(p,q,t);
            const unsigned row=W.Start();
            for (int k=-1;k<=1;k+=fold ? 1 : 2)
            {
                const double extent=width*(.74+.32*Bud(id,j*3+unsigned(k+1)+7));
                const Point side=right*(k*extent)-n*(k ? .21*extent : 0.);
                Mark(joint+side,n+right*(.39*k),right,u+.439*k,t,
                    green*(.82+.22*t+.057*k),f+.31*t);
            }
            if (j) W.Join(row-edges-1,row,edges);
            else for (unsigned k=0;k<edges;++k) W.Face(start,row+k,row+k+1);
        }
        const unsigned tip=W.Start();
        Mark(q,n,right,u,1.,green*1.15,f+.31);
        for (unsigned k=tip-edges-1;k+1<tip;++k) W.Face(k,tip,k+1);
        if (!L)
        {
            // Petioles attach to the actual folded ridge vertices. The
            // paired fan has enough room to resolve individual outer leaves.
            for (int k:{-1,1})
            {
                const auto v=G::Unit(a*.61+right*(k*.82)+n*(.24*Bud.Signed(id,18)));
                const auto h=G::Unit(G::Cross(v,n));
                const double size=4.5+3.4*Bud(id,19+unsigned(k>0));
                Palmate(q,v,h,green*(.88+.26*Bud(id,22)),size,f+.31);
            }
        }
    }

    void Branch(const T::Limb& twig,double hinge)
    {
        const double end=hinge+(twig.Lost ? 0. : .22);
        const Point green=Chlorophyll*((.71+.47*twig.Light)*(.81+.31*Bud(twig.Bud,81)));
        if (L==3)
        {
            if (twig.Lost) return;
            for (int sign:{-1,1})
            {
                const Point toe=twig.P[4]+G::Ray(twig.Bearing+.61*sign)*47.+G::Up*(16.*sign);
                Flush(twig.P[0],Contain(toe,Limit),.79*sign,48.+.16*twig.Reach,hinge,
                      twig.Bud+unsigned(sign>0),green,twig.P);
            }
            return;
        }
        Tube(twig,twig.Lost ? 2.5 : 1.91,hinge,end,false,twig.Lost);
        if (twig.Lost) return;
        for (unsigned i=1;i<=4;++i)
        {
            if (L==2 && (i%2)) continue;
            for (int sign:{-1,1})
            {
                const unsigned id=2048+twig.Bud*16+i*2+unsigned(sign>0);
                const double side=sign*(.82+.56*Bud(id,2));
                const double theta=twig.Bearing+side+.17*std::sin(twig.Bearing);
                const double lift=.51*Bud.Signed(id,3)+.32*twig.Light-.28*(i==1);
                const double span=(49.+34.*Bud(id,4))*(.92+.18*twig.Light);
                const Point q=twig.P[i]+(G::Ray(theta)+G::Up*lift)*span;
                const double size=(13.+.13*span)*(L==2 ? 1.69 : 1.);
                Flush(twig.P[i],Contain(q,Limit),sign*(.37+.81*Bud(id,5)),size,
                      hinge+.055*i,id,green);
            }
        }
        const Point tip=twig.P[4]+G::Ray(twig.Bearing)*64.+G::Up*(41.*twig.Light+17.);
        Flush(twig.P[4],Contain(tip,Limit),.46,26.,end,twig.Bud,green);
    }

    void DrawTree(const Graph& g)
    {
        T::Graph bole{};
        // Reverse the eccentric response used for spruce. Reuse its exact
        // basal seam, grip and terrain contact topology, with maple pigment.
        bole.Past=g.OldLight+.5*G::Tau;
        W.AxisWood(bole,g.Trunk,true);
        if (L<3) for (const auto& foot:g.Roots) W.Buttress(foot);
        for (auto& v:W.M.Vertices)
        {
            v.R*=.82f;v.G*=.92f;v.B*=1.12f;
        }
        if (L<3) Tube(g.Scar,4.8,0.,0.,false,true);
        for (const auto& fork:g.Forks)
        {
            Tube(fork.Shaft,fork.Radius,0.,.23,true,fork.Torn);
            for (unsigned i=0;i<6;++i) Branch(fork.Laterals[i],.0575*(i/2+2));
        }
    }
};
}

inline bool Build(const Plan& p,unsigned lod,T::Mesh& out)
{
    out.Id=out.Key=0;
    out.Vertices.clear();out.Indices.clear();
    if (!Valid(p) || lod>=4) return false;
    out.Vertices.reserve(T::MaxVertices[lod]);
    out.Indices.reserve(T::MaxIndices[lod]);
    G::Writer w{out,lod,{p.Key}};
    Detail::Painter draw{w,*Find(p.Form),Detail::Lineage(p),lod};
    draw.DrawTree(Grow(p));
    if (w.Failed)
    {
        out.Vertices.clear();out.Indices.clear();
        return false;
    }
    out.Id=p.Id;out.Key=p.Key;out.Lod=lod;
    return true;
}
}
