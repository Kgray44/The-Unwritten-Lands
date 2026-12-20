#pragma once
#include "TreeGraph.h"
#include <vector>

namespace Verdant::Arbor::TreeModel
{
struct Vertex
{
    float X,Y,Z,NX,NY,NZ,TX,TY,TZ,U,V,R,G,B,A;
};
static_assert(sizeof(Vertex)==60);
struct Mesh
{
    std::uint64_t Id{},Key{};
    unsigned Lod{};
    std::vector<Vertex> Vertices;
    std::vector<std::uint32_t> Indices;
};

namespace Growth
{
inline constexpr Point Bark{.132,.086,.060}, Green{.038,.076,.049},Heart{.26,.144,.071};

// One signed frame for every woody axis. Tube U runs around the axis,
// V along it in metres. UE clockwise triangles, tangent Y = N cross T.
struct Writer
{
    Mesh& M;
    unsigned L;
    Draw D;
    bool Failed=false;
    unsigned Start() const {return unsigned(M.Vertices.size());}
    void Face(unsigned a,unsigned b,unsigned c)
    {
        if (M.Indices.size()+3>MaxIndices[L]) {Failed=true;return;}
        M.Indices.push_back(a); M.Indices.push_back(b); M.Indices.push_back(c);
    }
    void Join(unsigned lo,unsigned hi,unsigned sides)
    {
        for (unsigned i=0;i<sides;++i)
        {
            Face(lo+i,hi+i,lo+i+1);
            Face(lo+i+1,hi+i,hi+i+1);
        }
    }
    void V(Point p,Point n,Point t,double u,double v,Point color,double flex)
    {
        if (Start()>=MaxVertices[L]) {Failed=true;return;}
        // Roll back the outermost laterals continuously. Preserve the
        // central woody graph, including all grips and root terminals.
        const double r2=p.X*p.X+p.Y*p.Y;
        if (r2>200.*200.)
        {
            const double r=std::sqrt(r2),s=(200.+39.*(r-200.)/(r-161.))/r;
            p.X*=s;p.Y*=s;
        }
        if (p.Z>1081.) p.Z=1081.+33.*(p.Z-1081.)/(p.Z-1048.);
        // Allow 7 cm vertical and sqrt(2)*34 cm lateral travel. Keep
        // 2 cm of soil clearance even at the adverse .52 full-disc grade.
        if (flex>0.)
        {
            const double floor=std::max(156.,10.+.52*(49.+std::hypot(p.X,p.Y)));
            if (p.Z<floor+22.) p.Z=floor+484./(44.+floor-p.Z);
        }
        n=Unit(n);
        t=Unit(t-n*Dot(n,t));
        M.Vertices.push_back({float(p.X),float(p.Y),float(p.Z),float(n.X),float(n.Y),float(n.Z),
            float(t.X),float(t.Y),float(t.Z),float(u),float(v),float(color.X),float(color.Y),
            float(color.Z),float(flex)});
    }
    void AxisWood(const Graph& g,const Axis& a,bool main)
    {
        const unsigned sides=main ? (L==0 ? 20 : L==1 ? 10 : L==2 ? 7 : 4) :
                                    (L==0 ? 8 : L==1 ? 6 : L==2 ? 4 : 3);
        unsigned prev=0;
        const bool broken=main && g.Snapped;
        for (unsigned i=0;i<a.Count;++i)
        {
            const unsigned row=Start();
            const Point p=a.P[i];
            const bool grip=main && p.Z>=56. && p.Z<=128.;
            const Point delta=a.P[std::min(a.Count-1,i+1)]-a.P[i ? i-1 : i];
            for (unsigned j=0;j<=sides;++j)
            {
                const double u=double(j%sides)/sides;
                const Point n=Ray(Tau*u);
                const double scallop=.063*std::sin(7.*Tau*u+.017*p.Z)+.045*std::cos(3.*Tau*u-.011*p.Z);
                const double flare=.22*Clip(1.-std::abs(p.Z-6.)/45.)*std::cos(7.*Tau*u-g.Past);
                const double load=.087*Dot(n,Ray(g.Past))*Ease((p.Z-155.)/370.);
                const double radius=a.Radius[i]*(grip ? 1. : 1.+scallop+flare+load);
                const double split=broken && i+1==a.Count ? radius*(.46*std::sin(5.*Tau*u)+.35*std::cos(7.*Tau*u)) : 0.;
                const Point q=p+n*radius+Up*split;
                const Point pigment=Mix(Point{.049,.038,.016},Bark,.33+.67*Clip(p.Z/43.));
                const Point normal=grip ? n : n-Up*(Dot(delta,n)/delta.Z);
                V(q,normal,Cross(Up,n),double(j)/sides,(p.Z+72.)*.01,pigment*(.93+1.31*scallop+.13*std::cos(11.*Tau*u)),0.);
            }
            if (i) Join(prev,row,sides);
            prev=row;
        }
        if (broken)
        {
            const unsigned k=Start();
            V(a.P[a.Count-1],Up,{1.,0.,0.},.5,(a.P[a.Count-1].Z+72.)*.01+.025,Heart,0.);
            for (unsigned j=0;j<sides;++j) Face(prev+j,k,prev+j+1);
        }
    }
    void Buttress(const Foot& root)
    {
        // Continuous lower seam, buried even on the adverse .52 slope.
        const unsigned n=L==0 ? 8 : L==1 ? 6 : 4;
        unsigned prev=0;
        double length=0.;
        for (unsigned i=0;i<5;++i)
        {
            const Point p=root.P[i];
            if (i) length+=std::sqrt(Dot(p-root.P[i-1],p-root.P[i-1]));
            const Point delta=root.P[std::min(4u,i+1)]-root.P[i ? i-1 : i];
            const Point side=Unit(Cross(Up,delta));
            const Point wide=Unit(Cross(delta,side));
            const double w=root.Width*(i==4 ? .069 : 1.-.19*i);
            const double bed=std::min(-.52*(std::hypot(p.X,p.Y)+w)-3.,p.Z-1.1);
            const unsigned row=Start();
            for (unsigned k=0;k<=n;++k)
            {
                const double t=Tau*double(k%n)/n,x=std::sin(t),z=std::cos(t);
                const double h=.5-.5*z;
                Point v=p+side*(w*x);
                v.Z=bed+(p.Z-bed)*h;
                V(v,side*x-wide*z,side*z+wide*x,double(k)/n,length*.01,
                  Mix(Point{.043,.031,.014},Bark,h*(.58+.42*Clip(v.Z/23.))),0.);
            }
            if (i) Join(prev,row,n);
            prev=row;
        }
    }
    void Wood(const Limb& b)
    {
        const unsigned n=L ? 3u : 5u;
        const double width=b.Lost ? 2.5 : 1.09+.014*b.Reach;
        unsigned prev=0;
        const unsigned last=b.Lost ? 2u : 4u;
        Point frame=Cross(Up,b.P[1]-b.P[0]);
        double length=0.;
        for (unsigned i=0;i<=last;++i)
        {
            const unsigned j=b.Lost ? i*2 : i;
            const Point a=Unit(b.P[std::min(4u,j+1)]-b.P[j ? j-1 : 0]);
            const Point h=Unit(Cross(a,frame));
            frame=Cross(h,a);
            const double f=.25*j;
            const double radius=width*(1.-(b.Lost ? .47 : .88)*f)*(i ? 1. : 1.32);
            if (i) length+=std::sqrt(Dot(b.P[j]-b.P[j-1],b.P[j]-b.P[j-1]));
            const unsigned row=Start();
            for (unsigned k=0;k<=n;++k)
            {
                const double angle=Tau*(k%n)/n;
                const Point norm=frame*std::cos(angle)+h*std::sin(angle);
                const Point chip=b.Lost && j==4 ? a*(.92*D.Signed(b.Bud,50+k%n)) : Point{};
                V(b.P[j]+norm*radius+chip,norm,Cross(a,norm),2.+double(k)/n,.01*length,
                  Bark*(.87+.15*norm.Z),b.Lost ? 0. : .48*f);
            }
            if (i) Join(prev,row,n);
            prev=row;
        }
        if (b.Lost)
        {
            const Point axis=Unit(b.P[4]-b.P[3]);
            const unsigned k=Start();
            V(b.P[4],axis,frame,2.5,.01*length+.03,Heart,0.);
            for (unsigned j=0;j<n;++j) Face(prev+j,k,prev+j+1);
        }
    }
    void Spray(Point p,Point q,Point elbow,double width,double roll,unsigned seed,
               double hinge,double tip,Point pigment,unsigned tier)
    {
        // Fold around the midrib up close. Both ends taper into a
        // single vertex. Preserve the atlas centre on the coarse chord.
        const Point axis=Unit(q-p);
        const Point side=Unit(Cross(axis,std::abs(axis.Z)>.99 ? Point{1.,0.,0.} : Up));
        const Point right=side*std::cos(roll)+Cross(axis,side)*std::sin(roll);
        const Point normal=Cross(right,axis);
        const double u=seed%2 ? 8.5 : 6.5;
        const unsigned first=Start();
        V(p,normal,right,u,0.,pigment*.78,hinge);
        const unsigned count=tier>=2 ? 1u : 2u;
        const int step=tier ? 2 : 1;
        const unsigned edges=tier ? 1u : 2u;
        for (unsigned j=0;j<count;++j)
        {
            const double t=count==1 ? .49 : j ? .78 : .16;
            const Point middle=count==1 ? elbow : Mix(p,q,t);
            const unsigned begin=Start();
            for (int k=-1;k<=1;k+=step)
            {
                const double fold=tier==0 && k ? -.22*width : 0.;
                const double x=width*k*(count==1 ? 1.18 : .85);
                V(middle+right*x+normal*fold,normal+right*(.31*k),right,
                  u+k*(tier==3 ? .46 : .38),t,pigment*(.76+.38*t+.036*k),hinge+t*(tip-hinge));
            }
            if (!j)
                for (unsigned i=0;i<edges;++i) Face(first,begin+i,begin+i+1);
            else Join(begin-edges-1,begin,edges);
        }
        const unsigned end=Start();
        V(q,normal,right,u,1.,pigment*1.14,tip);
        for (unsigned i=end-edges-1;i+1<end;++i) Face(i,end,i+1);
    }
    void Needles(Point p,Point q,unsigned seed,double flex,Point color)
    {
        // Resolved short radial needles on the current terminal flush.
        const Point b=Unit(q-p);
        const Point x=Unit(Cross(b,std::abs(b.Z)>.99 ? Point{1.,0.,0.} : Up));
        const Point y=Cross(b,x);
        for (unsigned k=0;k<18;++k)
        {
            const double angle=k*2.399963+seed;
            const Point n=x*std::cos(angle)+y*std::sin(angle);
            const Point t=Cross(n,b);
            const double along=.78+.0115*k;
            const Point middle=Mix(p,q,along);
            const Point head=middle+n*(1.05+.69*D(seed,100+k))+b*.74;
            const double weight=flex+.27*along;
            const unsigned start=Start();
            const Point normal=Unit(Cross(t,head-middle));
            V(middle-t*.074,normal,t,10.,0.,color,weight);
            V(middle+t*.074,normal,t,11.,0.,color,weight);
            V(head,normal,t,10.5,1.,color*1.13,weight);
            Face(start,start+2,start+1);
        }
    }
    void Bough(const Limb& b)
    {
        if (L<2) Wood(b);
        if (b.Lost) return;
        const Point color=Green*((.79+.36*b.Light)*(.78+.36*D(b.Bud,21)));
        if (L==3)
        {
            for (int sign:{-1,1})
            {
                const Point tip=b.P[4]+Ray(b.Bearing+.58*sign)*(.22*b.Reach)+Up*(6.+.05*b.Reach-19.*b.Load);
                const auto bend=b.P[2]+Ray(b.Bearing+1.32*sign)*(.11*b.Reach);
                Spray(b.P[0],tip,bend,5.+.145*b.Reach,.72*sign,
                      b.Bud+unsigned(sign>0),0.,.75,color,3);
            }
            return;
        }
        if (L==2)
        {
            const double w=3.+.047*b.Reach;
            Spray(b.P[0],b.P[2],b.P[1],w,.37,b.Bud,0.,.24,color,2);
            Spray(b.P[2],b.P[4],b.P[3],w,-.37,b.Bud, .24,.48,color,2);
        }
        const unsigned pairs=L==0 ? 5u : L==1 ? 3u : 2u;
        for (unsigned i=0;i<pairs;++i)
        for (int sign:{-1,1})
        {
            // Retain specific daughter shoots at the next tier. Resolved
            // terminal and intermediate flushes never reseed a neighbour.
            const unsigned rank=L==2 ? i+1 : i;
            const unsigned key=b.Bud*16+2*rank+unsigned(sign>0);
            const double t=rank<3 ? .25*(rank+1) :
                (rank==3 ? .14 : .87)+.04*D.Signed(key,31);
            const Point p=Along(b,t);
            const double a=b.Bearing+sign*(.64+.78*D(key,32));
            const double length=(11.+(.24+.22*D(key,33))*b.Reach)*(1.-.34*t);
            const double droop=(.21+.71*D(key,34)-.82*b.Light-.17*t)*length;
            const double floor=161.+26.*D(key,35);
            Point q=p+Ray(a)*length;
            q.Z=std::max(floor,p.Z-droop-38.*t*b.Load);
            const double w=(2.+.23*length)*(L==2 ? 1.76 : L==1 ? 1.20 : 1.);
            const double roll=sign*(.36+.83*D(key,36));
            Spray(p,q,Mix(p,q,.49),w,roll,key,.48*t,.48*t+.27,color,L);
        }
        const Point p=b.P[4];
        Point tip=p+Ray(b.Bearing)*(10.+.22*b.Reach);
        tip.Z=std::max(173.,p.Z+6.+30.*b.Light-26.*b.Load);
        Spray(p,tip,Mix(p,tip,.49),4.+.055*b.Reach,.32,b.Bud,.48,.75,color,L);
        if (!L && p.Z<424.) Needles(p,tip,b.Bud,.48,color);
    }
};

inline bool Emit(const Graph& g,const Plan& plan,unsigned tier,Mesh& out)
{
    Writer w{out,tier,{plan.Key}};
    w.AxisWood(g,g.Stem,true);
    if (g.Fork) w.AxisWood(g,g.Relay,false);
    if (tier<3) for (const auto& root:g.Roots) w.Buttress(root);
    for (unsigned i=0;i<g.Count;++i) w.Bough(g.Arms[i]);
    const auto& top=g.Snapped ? g.Relay : g.Stem;
    for (unsigned i=0;i<4;++i)
    {
        const double a=Tau*w.D(201+i);
        const Point p=Station(top,top.P[top.Count-1].Z-31.+3.*i);
        const Point tip=top.P[top.Count-1]+Ray(a)*12.+Up*7.;
        w.Spray(p,tip,Mix(p,tip,.49),6.,.71*std::sin(a),i,0.,.31,Green,tier);
    }
    return !w.Failed;
}
}

inline bool Build(const Plan& plan,unsigned lod,Mesh& out)
{
    out.Id=out.Key=0;
    out.Vertices.clear();
    out.Indices.clear();
    if (!Valid(plan) || lod>3) return false;
    // A worker can reuse a single buffer per tier. Bound transient capacity
    // as well as the emitted counts. Only populated ranges go to the batch.
    out.Vertices.reserve(MaxVertices[lod]);
    out.Indices.reserve(MaxIndices[lod]);
    const auto g=Grow(plan);
    if (!Growth::Emit(g,plan,lod,out))
    {
        out.Vertices.clear();
        out.Indices.clear();
        return false;
    }
    out.Id=plan.Id;
    out.Key=plan.Key;
    out.Lod=lod;
    return true;
}
}
