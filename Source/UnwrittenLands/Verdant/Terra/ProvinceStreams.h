#pragma once
#include "ProvinceGrid.h"
#include "../Province.h"

namespace Terra::Province::Detail
{
using Chart=Verdant::Province::Chart;
using Point=Verdant::Province::Point;
static_assert(Verdant::Province::Revision==1 && Verdant::Province::ExtentM==Half &&
              Verdant::Province::TileM==Span && Verdant::Province::PitchM==1);

struct Projection
{
    double Along=0.,Stage=0.,Radius=0.,Depth=0.,Distance=4096.,Side=0.,Bend=0.;
    int Reach=-1,StationIndex=0;
    double Shift=0.,Mean=0.;
    double Bank() const
    {
        if (Shift==0.) return Distance-Radius;
        // Signed margin across unequal banks is continuous through the
        // axis. At end caps retain the along-axis component as well.
        return std::sqrt(std::max(0.,Distance*Distance-Side*Side)+(Side-Shift)*(Side-Shift))-Mean;
    }
};

struct ReachSet
{
    std::array<Projection,4> Arms{};
    const Projection& TrunkOrTributary() const
    {
        const auto& a=Arms[1].Distance<Arms[0].Distance?Arms[1]:Arms[0];
        return Arms[2].Distance<a.Distance?Arms[2]:a;
    }
    const Projection& Nearest() const
    {
        const auto& p=TrunkOrTributary();
        return Arms[3].Distance<p.Distance?Arms[3]:p;
    }
    // The nearest axis can be outside its own narrower bed. Only the
    // actual side incision may acquire terminals. Protect the main
    // centre stencil and let the original owner win equal distances.
    const Projection& Receiving() const
    {
        const auto& p=TrunkOrTributary();
        const auto& side=Arms[3];
        if (side.Reach!=3 || side.Bank()>-.28 || Arms[0].Distance<=1.5) return p;
        return p.Bank()>-.28 || side.Distance<p.Distance ? side : p;
    }
    double Margin() const {return std::min({Arms[0].Bank(),Arms[1].Bank(),Arms[2].Bank(),Arms[3].Bank()});}
};

// Directed polylines, metres upstream to sea. Two branch ends are exactly
// the main station including its stage, bed depth and width. No water debit.
struct Network
{
    std::array<std::vector<Station>,4> Line;
    GravelBar Bar{};
    MouthForm Form{};
    std::array<Fall,3> Drops{};
    std::array<Spring,3> Springs{};
    unsigned FallsRevision=0;
    int Join[3]{-1,-1,-1},Mouth=-1;
    struct Segment {int R,I;double X,Y,DX,DY,Length,Curve;};
    std::vector<Segment> Segments;
    struct Bin {std::vector<int> Local;double Near=4096.;};
    static constexpr int BinSize=32,Rows=2*Half/BinSize;
    std::vector<Bin> Bins;
    static int Slot(double x,double y)
    {
        const auto axis=[](double v){return std::min(Rows-1,int((v+Half)/BinSize));};
        return axis(x)+axis(y)*Rows;
    }
    static double Distance2(const Segment& s,double x,double y,double& at)
    {
        at=std::clamp((x-s.X)*s.DX+(y-s.Y)*s.DY,0.,s.Length);
        const double u=x-s.X-s.DX*at,v=y-s.Y-s.DY*at;
        return u*u+v*v;
    }
    template<std::size_t N>
    bool Trace(const std::array<Point,N>& guide,int r,const Coast::Field& f,bool variable,
               bool tide=false)
    {
        auto& p=Line[r];
        p.push_back({guide[0].X,guide[0].Y,0.,0.,0.,0.});
        for (int i=1;i<int(N);++i)
        {
            const auto a=guide[i-1],b=guide[i],prev=guide[std::max(0,i-2)],next=guide[std::min(int(N)-1,i+1)];
            const double dx=b.X-a.X,dy=b.Y-a.Y,len=std::hypot(dx,dy);
            if (!(len>4. && len<650.)) return false;
            // The offshore Hermite span can inherit a tangent much
            // longer than its chord. In chord units the derivative has
            // Bernstein weights [a, 2.5-a, .5]. Preserve tangent direction
            // and bound its length so 0<a<=2. No perturbation on this span.
            double scale=1.;
            if (tide && !r && i==8)
            {
                const double tx=b.X-prev.X,ty=b.Y-prev.Y;
                if (!(tx*dx+ty*dy>0.)) return false;
                scale=std::min(1.,4.*len/std::hypot(tx,ty));
            }
            const int count=int(std::ceil(len/3.));
            for (int j=1;j<=count;++j)
            {
                const double t=double(j)/count,u=1.-t;
                const auto curve=[&](double q,double v,double l,double h){
                    if (scale<1.) return q+(v-q)*t*t*(3.-2.*t)+.5*t*u*((v-l)*scale*u-(h-q)*t);
                    return q+(v-q)*t*t*(3.-2.*t)+.5*t*u*((v-l)*u-(h-q)*t);};
                // Perturbations vanish in value and derivative at anchors.
                const double wave=(!r && i>=7)?0.:std::min(11.,.069*len)*16.*u*u*t*t*
                    f.Noise(p.back().AlongM,19.*r,69.,2821+r);
                const double x=j==count?b.X:curve(a.X,b.X,prev.X,next.X)-wave*dy/len;
                const double y=j==count?b.Y:curve(a.Y,b.Y,prev.Y,next.Y)+wave*dx/len;
                const double step=std::hypot(x-p.back().X,y-p.back().Y);
                if (tide && !r && i==8 && !((x-p.back().X)*dx+(y-p.back().Y)*dy>0.)) return false;
                if (!Inside(x,y) || !(step>.001 && step<12.)) return false;
                p.push_back({x,y,p.back().AlongM+step,0.,0.,0.});
            }
            if (r==0)
            {
                if (i==3) Join[1]=int(p.size())-1;
                if (i==5) Join[2]=int(p.size())-1;
                if (i==7) Mouth=int(p.size())-1;
            }
        }
        const auto& end=r?Line[0][Join[r]]:p[Mouth];
        if (r && (end.X!=p.back().X || end.Y!=p.back().Y)) return false;
        const double total=r?p.back().AlongM:p[Mouth].AlongM;
        const double outlet=r?end.StageM:0.;
        for (auto& s:p)
        {
            const double run=std::max(0.,total-s.AlongM);
            const double progress=1.-run/total;
            const double rough=f.Noise(s.X,s.Y,83.,2826);
            const double grade=r?.039:.018;
            s.StageM=outlet+run*(grade+(r?.026:.016)*run/total);
            const double flare=(r || variable)?0.:1.-Coast::Ramp(0.,129.,run);
            const double width=(r?2.15:2.9)+(r?.54:1.8)*progress+.41*rough+7.8*flare;
            const double depth=.94+.43*progress+1.32*flare;
            const double blend=r?1.-Coast::Ramp(0.,26.,run):0.;
            s.HalfWidthM=r?Coast::Mix(width,end.HalfWidthM,blend):width;
            s.DepthM=r?Coast::Mix(depth,end.DepthM,blend):depth;
        }
        if (r)
        {
            p.back().StageM=end.StageM;
            p.back().HalfWidthM=end.HalfWidthM;
            p.back().DepthM=end.DepthM;
        }
        for (auto& s:p) s.LeftM=s.RightM=s.HalfWidthM;
        Append(r);
        return true;
    }
    void Append(int r)
    {
        const auto& p=Line[r];
        for (int j=1;j<int(p.size());++j)
        {
            const auto& a=p[j-1];const auto& b=p[j];
            const double l=b.AlongM-a.AlongM;
            const auto& prior=p[std::max(0,j-4)];
            const auto& later=p[std::min(int(p.size())-1,j+3)];
            const double bend=((a.X-prior.X)*(later.Y-b.Y)-(a.Y-prior.Y)*(later.X-b.X))/
                ((a.AlongM-prior.AlongM)*(later.AlongM-b.AlongM)+1.);
            Segments.push_back({r,j-1,a.X,a.Y,(b.X-a.X)/l,(b.Y-a.Y)/l,l,std::clamp(bend*4.,-1.,1.)});
        }
    }
    bool Build(const Chart& c,bool variable=false,bool tide=false)
    {
        const Coast::Field f{c.Seed,Half,175.};
        if (!Trace(c.Main,0,f,variable,tide) || !Trace(c.Left,1,f,variable) || !Trace(c.Right,2,f,variable)) return false;
        Bins.resize(Rows*Rows);
        Index(0);
        return true;
    }
    // After adding an arm retain every previous candidate. Lowering Near
    // can only shrink the search bound, so no previous query loses a hit.
    void Index(int first)
    {
        std::vector<double> distance(Segments.size());
        for (int i=0;i<Rows*Rows;++i)
        {
            const double x=(i%Rows+.5)*BinSize-Half,y=(i/Rows+.5)*BinSize-Half;
            auto& b=Bins[i];
            double t=0.;
            for (size_t j=first;j<Segments.size();++j)
            {
                distance[j]=std::sqrt(Distance2(Segments[j],x,y,t));
                b.Near=std::min(b.Near,distance[j]);
            }
            // A point can move <=22.63 m from the bin centre. Retain
            // the nearest segment, the 96 m carving apron of EVERY
            // arm, and every potentially limiting bank over an 8 m disc.
            const double limit=std::max(120.,b.Near+78.);
            for (int j=first;j<int(Segments.size());++j)
                if (distance[j]<=limit) b.Local.push_back(j);
        }
    }
    ReachSet Project(double x,double y) const
    {
        ReachSet out;
        double best[4]={1.e12,1.e12,1.e12,1.e12},along[4]{};
        int which[4]={-1,-1,-1,-1};
        for (int k:Bins[Slot(x,y)].Local)
        {
            const auto& s=Segments[k];
            double t;
            const double d=Distance2(s,x,y,t);
            if (d<best[s.R]) {best[s.R]=d;along[s.R]=t;which[s.R]=k;}
        }
        for (int r=0;r<4;++r)
        {
            if (which[r]<0) continue;
            const auto& s=Segments[which[r]];
            const auto& a=Line[r][s.I];const auto& b=Line[r][s.I+1];
            const double t=along[r]/s.Length;
            auto& v=out.Arms[r];
            v={a.AlongM+along[r],Coast::Mix(a.StageM,b.StageM,t),
                Coast::Mix(a.HalfWidthM,b.HalfWidthM,t),Coast::Mix(a.DepthM,b.DepthM,t),
                std::sqrt(best[r]),s.DX*(y-a.Y)-s.DY*(x-a.X),s.Curve,r,s.I+(t>.5)};
            if ((!r && Form.Revision) || FallsRevision)
            {
                const double left=Coast::Mix(a.LeftM,b.LeftM,t),right=Coast::Mix(a.RightM,b.RightM,t);
                v.Mean=.5*(left+right);
                v.Shift=.5*(left-right);
                v.Radius=v.Side>=0.?left:right;
            }
        }
        return out;
    }
    // Lower bound on bank clearance. Each capsule encloses the entire
    // tapered segment. No assumption about stage, edits or flooding.
    double Clearance(double x,double y,double radius) const
    {
        double gap=4096.;
        for (int k:Bins[Slot(x,y)].Local)
        {
            const auto& s=Segments[k];
            const auto& p=Line[s.R];
            double t;
            gap=std::min(gap,std::sqrt(Distance2(s,x,y,t))-radius-
                std::max({p[s.I].LeftM,p[s.I].RightM,p[s.I+1].LeftM,p[s.I+1].RightM}));
        }
        return gap;
    }
    std::uint64_t Bytes() const
    {
        std::uint64_t n=Bins.capacity()*sizeof(Bin)+Segments.capacity()*sizeof(Segment);
        for (const auto& b:Bins) n+=b.Local.capacity()*sizeof(int);
        for (const auto& p:Line) n+=p.capacity()*sizeof(Station);
        return n;
    }
};
}
