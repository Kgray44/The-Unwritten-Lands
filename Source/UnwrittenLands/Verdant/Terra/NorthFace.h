#pragma once
#include "Outcrop.h"

namespace Terra::North
{
// The visible shoulder is oblique to the southern shelves. The footprint
// starts two metres inside the first native cell, on the same diagonal.
using Support=Ground::Grid<8,140,3,4>;
constexpr int X0=10,Y0=142,Steps=12,W=8*Steps+1,H=12*Steps+1;
constexpr double Pitch=1./Steps,Margin=.13,Taper=.65;
static_assert(Margin*Margin>2.*Pitch*Pitch);

class Masks
{
    std::array<Outcrop::Disk,Outcrop::MaxExclusions> Disks{};
    int Used=0;
    bool Complete=true;
public:
    bool Valid() const {return Complete;}
    int Count() const {return Used;}
    void Add(double x,double y,double r)
    {
        if (!Complete) return;
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(r) || !(r>0.))
        {
            Complete=false;
            return;
        }
        const double dx=x-std::clamp(x,10.,18.),dy=y-std::clamp(y,142.,154.);
        const double d=r+Margin+Taper;
        if (dx*dx+dy*dy>d*d) return;
        if (Used==Outcrop::MaxExclusions) {Complete=false;return;}
        Disks[Used++]={x,y,r};
    }
    double Gap(double x,double y) const
    {
        double gap=Taper;
        for (int i=0;i<Used;++i)
        {
            const auto& p=Disks[i];
            const double u=x-p.X,v=y-p.Y,d=p.Radius+Margin;
            if (u*u+v*v<(d+gap)*(d+gap)) gap=std::min(gap,std::sqrt(u*u+v*v)-d);
            if (gap<=0.) return 0.;
        }
        return gap;
    }
};

// Only weathering and hardness, never height or water. See NorthBake.
constexpr unsigned char Facies[]={
#include "NorthField.inl"
};
static_assert(std::size(Facies)==9*13);
struct Mineral {double Quartz=0.,Iron=0.,Wear=0.;};
inline Mineral Read(int i,int j)
{
    const int x=std::min(7,i/Steps),y=std::min(11,j/Steps),k=x+9*y;
    const double u=i*Pitch-x,v=j*Pitch-y;
    Mineral m;
    auto add=[&](unsigned char b,double weight)
    {
        const int type=b>>6;
        m.Quartz+=weight*(type==0);
        m.Iron+=weight*(type==2);
        m.Wear+=weight*((b&63)-32);
    };
    add(Facies[k+(u+v>1.?10:0)],std::abs(1.-u-v));
    add(Facies[k+1],std::min(u,1.-v));
    add(Facies[k+9],std::min(v,1.-u));
    return m;
}

inline Outcrop::Point Lamina(int i,int j,const Coast::Field& f,const Ground::Frame& frame,const Masks& masks)
{
    using Coast::Ramp;
    using Coast::Mix;
    const double x=X0+i*Pitch,y=Y0+j*Pitch,z=frame.Z;
    const double edge=std::min({masks.Gap(x,y),x-X0,18.-x,y-Y0,154.-y});
    const double strength=frame.Strength()*Ramp(0.,.39,edge);
    const Outcrop::Point buried{x,y,z-.017,-.017,.13f,.115f,.10f,0.f};
    if (strength<=0.) return buried;
    const auto m=Read(i,j);
    // Same tilted beds as the shelf. Varies along strike and across
    // the actual face, preserving the V01 sea opening and ridgeline.
    const double p=z-.118*y;
    const double along=.33916*(x-14.)-.93425*(y-148.)-.11024*(z-74.);
    const double seam=f.Noise(x,y,1.41,7351);
    const double grit=f.Noise(x,y,.31,7352);
    const double across=p-56.6-.24*seam;
    const double waist=std::abs(across+.10*along)-2.94+.035*along*along;
    const double exposed=strength*(1.-Ramp(-.83,.39,waist+.31*grit+.29*seam-.31*m.Quartz));
    if (exposed<=.30) return buried;
    const double line=p+.29*std::sin(1.16*p)+.09*std::sin(2.6*p)+.037*seam;
    const int layer=int(std::floor(line));
    const double t=line-layer;
    const double dip=Ramp(.015,.18,t)*(1.-Ramp(.69,1.,t));
    const double joint=(x+.32*y-.17*z+.075*seam)/1.87;
    const double intact=Ramp(.012,.092,std::abs(joint-std::round(joint)));
    const double band=Coast::Unit(f.Seed,layer,0,7353);
    const double vein=Ramp(.53,.69,t)*(1.-Ramp(.69,.83,t))*m.Quartz;
    const double wear=Ramp(-10.,21.,m.Wear);
    const double relief=.74+.18*m.Quartz+.08*band-.20*wear;
    const double lip=.003+.026*dip*intact*relief;
    const double lift=Mix(-.017,lip,exposed*(.68+.32*intact));
    const double alpha=Ramp(0.,.009,lift)*Ramp(.25,.90,exposed);
    const double shade=(.73+.22*dip+.12*grit+.08*band)*(.81+.19*intact);
    return {x,y,z+lift,lift,float(shade*(.129+.024*m.Quartz+.046*m.Iron)+.052*vein),
        float(shade*(.124+.017*m.Quartz+.013*m.Iron)+.050*vein),
        float(shade*(.111+.011*m.Quartz-.012*m.Iron)+.044*vein),float(alpha)};
}

template<class Dry>
Outcrop::Skin Build(const Coast::Field& f,int recipe,Coast::U32 digest,int authored,bool cleared,
                    const Masks& masks,const Dry& dry,Support& base)
{
    if (!cleared || !masks.Valid() || recipe!=7 || f.Seed!=1166 || f.Radius!=512. ||
        f.Relief!=84. || digest!=Outcrop::Windward || authored!=1 || !base.Load(f,dry,50.)) return {};
    for (int j=0;j<4;++j)
    for (int i=0;i<3;++i)
    for (int q:{1,3})
    {
        const double x=8+4*i+q,y=140+4*j+q;
        double z=0.;
        if (!dry(x,y,z) || !(std::abs(base.At(x,y).Z-z)<=.0001)) return {};
    }
    Outcrop::Skin skin;
    skin.Points.reserve(W*H);
    skin.Faces.reserve(3*(W-1)*(H-1));
    const auto emit=[&](int a,int b,int c)
    {
        if (std::max({skin.Points[a].Offset,skin.Points[b].Offset,skin.Points[c].Offset})>0.)
            skin.Faces.insert(skin.Faces.end(),{a,b,c});
    };
    for (int j=0;j<H;++j)
    for (int i=0;i<W;++i)
    {
        auto frame=base.At(X0+i*Pitch,Y0+j*Pitch);
        skin.Points.push_back(Lamina(i,j,f,frame,masks));
        if (!i || !j) continue;
        const int k=j*W+i;
        emit(k-W-1,k-1,k-W);
        emit(k-W,k-1,k);
    }
    Ground::Feather(skin.Points,W);
    return skin;
}
}
