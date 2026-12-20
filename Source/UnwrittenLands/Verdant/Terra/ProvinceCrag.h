#pragma once
#include "ProvinceSurveyGrid.h"

// A finite set of attached bedrock ribs. The accepted channel, support
// triangles, soil and canopy stay in place. XYZ in island metres.
namespace Terra::Province::Crag
{
struct Point { double X,Y,Z; };
struct Block
{
    Point Centre;
    double AxisX,AxisY,HalfLength,HalfWidth,Height;
    unsigned Key;
    int Side;
};
struct Random
{
    unsigned State;
    double Next()
    {
        State=State*1664525u+1013904223u;
        return double(State>>8)/16777216.;
    }
};
inline double Radius(const Block& b) {return std::hypot(b.HalfLength,b.HalfWidth);}
inline bool Touches(const Block& b,double x,double y,double r)
{
    const double u=x-b.Centre.X,v=y-b.Centre.Y;
    const double a=std::max(0.,std::abs(u*b.AxisX+v*b.AxisY)-b.HalfLength);
    const double c=std::max(0.,std::abs(v*b.AxisX-u*b.AxisY)-b.HalfWidth);
    return a*a+c*c<=r*r;
}

template<class Keep,class Clear,class Add>
bool Build(const Ground& g,const Survey::Grid& grid,const Keep& keep,const Clear& clear,const Add& add)
{
    if (!grid.Fall) return true;
    const auto& site=*grid.Fall;
    const auto course=g.Course(site.Reach);
    const auto& lip=course[site.Drop.Upper];
    const auto& toe=course[site.Drop.Lower];
    const double span=std::hypot(toe.X-lip.X,toe.Y-lip.Y);
    if (!(span>.01)) return false;
    const double dx=(toe.X-lip.X)/span,dy=(toe.Y-lip.Y)/span;
    Random rng{unsigned(site.Terrain)^unsigned(site.Terrain>>32)};
    // One dominant joint direction on each shoulder. Search down the
    // steepest part of each section, never chase the observer's position.
    for (int side:{-1,1})
    {
        const double joint=(rng.Next()-.5)*.44;
        double offset=std::max(2.,lip.HalfWidthM-.5);
        // Narrow splits near the cut can occupy smaller dry shelves.
        // Their stream does not shift the broader shoulder sequence.
        Random split{rng.State^0xf5e04d8du};
        double edgeOffset=lip.HalfWidthM+2.;
        int accepted=0;
        for (int i=-6;i<18 && offset<26. && accepted<18;++i)
        {
            if (!keep()) return false;
            const bool thin=i<0;
            Random& stream=thin ? split : rng;
            const double w=thin ? .41+.36*stream.Next() : .68+1.26*stream.Next();
            const double l=thin ? .91+.56*stream.Next() : 1.42+1.08*stream.Next();
            const double angle=joint+.23*(stream.Next()-.5);
            const double u=dx*std::cos(angle)-dy*std::sin(angle);
            const double v=dy*std::cos(angle)+dx*std::sin(angle);
            const double lateral=side*((thin ? edgeOffset : offset)+w);
            if (thin) edgeOffset+=w*(1.1+.36*stream.Next());
            else offset+=w*(1.3+.53*stream.Next());
            const double cut=.16+.74*stream.Next();
            Block best{};
            double score=0.;
            const unsigned key=stream.State;
            for (int j=-6;j<=26;++j)
            {
                const double along=.5*j+cut;
                const double x=lip.X+dx*along-dy*lateral,y=lip.Y+dy*along+dx*lateral;
                const auto s=g.Sample(x,y);
                if (!s || s->BankM<w || s->Bedrock<.32 || s->Grade<.52 || s->ElevationM<8.) continue;
                const auto rear=g.Sample(x-u*l,y-v*l),front=g.Sample(x+u*l,y+v*l);
                if (!rear || !front) continue;
                const double rise=rear->ElevationM-front->ElevationM;
                const double value=rise*(.75+.25*s->Bedrock)-.035*std::abs(along-span*.5);
                if (value<=score || rise<1.9) continue;
                // Not every slab reaches the rim. A shorter broken face
                // can expose a shoulder midway up the original escarpment.
                const double loss=(key%5u==0u ? .34 : key%3u==0u ? .17 : .0);
                const double top=rear->ElevationM+.14+cut-loss*rise;
                const double low=std::min(front->ElevationM,s->ElevationM)-1.45;
                const Block b{{x,y,low},u,v,l,w,top-low,key,side};
                const double r=Radius(b);
                if (s->BankM<r+.12 || top-s->ElevationM<.60) continue;
                bool ok=true;
                double base=low;
                for (int k=0;k<=site.Intervals && ok;++k)
                {
                    const auto p=site.At(k);
                    ok=!Touches(b,p.X,p.Y,1.6);
                }
                if (!ok || !clear(b)) continue;
                // No submerged corner of a 1 m triangle can contribute
                // water within this footprint, including the diagonals.
                for (int a=int(std::floor(x-r))-1;ok && a<=int(std::ceil(x+r))+1;++a)
                for (int c=int(std::floor(y-r))-1;ok && c<=int(std::ceil(y+r))+1;++c)
                {
                    if (!Touches(b,a,c,1.42)) continue;
                    const auto h=g.At(a,c);
                    // Every underlying face is linear. Staying below all
                    // three vertices keeps the entire base buried.
                    if (h) base=std::min(base,h->ElevationM-.35);
                    ok=h && grid.Offset(a,c,1)>=0 && h->ElevationM>1. &&
                        (h->BankM>0. || h->ElevationM>=h->StageM+.05);
                }
                if (ok) {best=b;best.Centre.Z=base;best.Height=top-base;score=value;}
            }
            if (score>0.) {add(best);++accepted;}
        }
    }
    return keep();
}

// Trace one inclined bed across the gap. Only move an existing ledge
// close to that horizon. Keep its thickness, missing sections, the dry
// footprint, buried base and skyline intact. Distances in metres.
struct Stratum
{
    double X,Y,Stage,Drop;

    int Align(Point (&ring)[7][10]) const
    {
        const auto error=[&](Point p){
            return -.52*Drop-(p.Z-Stage-.118*(p.Y-Y)+.09*(p.X-X));
        };
        const int h=std::abs(error(ring[1][0]))<std::abs(error(ring[3][0])) ? 1 : 3;
        if (!(Drop>0. && std::abs(error(ring[h][0]))<=.65)) return 0;
        double shift[10];
        for(int j=0;j<10;++j)
        {
            const double low=ring[h-1][j].Z+.15-ring[h][j].Z;
            const double high=ring[h+2][j].Z-.15-ring[h+1][j].Z;
            if (!(low<=0. && high>=0.)) return 0;
            shift[j]=std::clamp(.8*error(ring[h][j]),std::max(low,-.52),std::min(high,.52));
        }
        for(int j=0;j<10;++j)
        {
            ring[h][j].Z+=shift[j];
            ring[h+1][j].Z+=shift[j];
        }
        return h;
    }
};

// A tapered joint face with chipped corners, ledge setbacks, shear
// fractures and a sloping crown. The overlapping roots are buried in the
// parent slope. Rings run counter-clockwise in the horizontal plane.
template<class Emit>
int Fracture(const Block& b,const Emit& emit,bool buttress=false,const Stratum* bed=nullptr)
{
    Random rng{b.Key^0x96ba13u};
    const double dip=(rng.Next()-.5)*std::min(1.85,b.Height*.33);
    const double tilt=-std::min(.9,b.Height*.16)*rng.Next();
    const auto place=[&](double a,double c,double t){
        const double x=a*b.HalfLength,y=c*b.HalfWidth;
        return Point{b.Centre.X+x*b.AxisX-y*b.AxisY,b.Centre.Y+y*b.AxisX+x*b.AxisY,
            b.Centre.Z+b.Height*t+t*(dip*c+tilt*a)};
    };
    constexpr int N=10;
    const double f=.18+.26*rng.Next(),g=.55+.23*rng.Next();
    const double steps[]={0.,f,f+.044,g,g+.059,.92,1.};
    const double notch=.15+.38*rng.Next();
    const double shelf=.33+.46*rng.Next();
    const double relief[]={.98,1.,1.-notch,.94,shelf,.84,.45};
    const double bevel=.38*(rng.Next()-.5);
    const double edge[][2]={{1.,-.56},{.93,.28},{.86,.79},{.35,1.},{-.72,.95},
        {-1.,.57},{-.98,-.59},{-.66,-.98},{.18,-1.},{.80,-.87}};
    Point ring[7][N];
    double r[N];
    for (double& a:r) a=1.-.14*rng.Next();
    for(int h=0;h<7;++h)
    {
        for (int j=0;j<N;++j)
        {
            const double a=edge[j][0],c=edge[j][1];
            const double cut=(a>0.?relief[h]:.98)*r[j];
            const double side=1.-.13*steps[h]-(h==6?.22:0.);
            const double lateral=rng.Next();
            const double axial=rng.Next();
            const double drift=bevel*(2.*steps[h]-1.);
            const double x=a*(cut-.13*axial);
            const double y=c*(side-.11*lateral);
            const double along=y*(1.-std::abs(drift))+drift;
            if (!buttress || h>3 || a<=0.)
            {
                ring[h][j]=place(x,along,steps[h]);
                continue;
            }
            // Keep the accepted oriented box. The lowest rings flare
            // toward the slope foot. A diagonal break shortens the seam
            // against the next mass, leaving the summit unchanged.
            const double flare=h==0 ? .93 : h==1 ? .85 : h==2 ? .30 : .0;
            const double split=(b.Key&1u ? .13 : -.13)*c;
            const double bias=h==0 ? 0. : split*(h==3 ? .3 : .6);
            const double target=a>.7 ? .996-.045*std::abs(c) : a+.14;
            ring[h][j]=place(x+(target-x)*flare,along+(c-along)*flare,steps[h]+bias);
        }
    }
    const int aligned=bed && buttress ? bed->Align(ring) : 0;
    for(int j=0;j<N;++j)
    {
        const int k=(j+1)%N;
        emit(place(0.,0.,0.),ring[0][k],ring[0][j],.52);
        emit(place(0.,0.,1.015),ring[6][j],ring[6][k],1.07);
        double vein=.74+.24*rng.Next();
        for(int h=0;h<6;++h)
        {
            const double tone=vein*(h==1 || h==3 ? .62 : h==0 ? .78 : 1.);
            emit(ring[h][j],ring[h][k],ring[h+1][k],tone);
            emit(ring[h][j],ring[h+1][k],ring[h+1][j],tone);
        }
    }
    return aligned;
}
}
