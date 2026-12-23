#pragma once
#include "ForestContact.h"
#include "../Arbor/Stand.h"

namespace Terra::Woodland
{
// Coordinates along the bole are in unscaled local +X metres. Burial,
// station gaps and supported lengths are measured in actual metres.
struct ContactRange
{
    double Start,End;
    bool operator==(const ContactRange&) const=default;
};
struct Level
{
    std::array<ContactRange,24> Ranges{};
    unsigned Count=0;
    double MaxBurialM=0.,LongestFreeM=0.,ContactM=0.;
    // Signed vertical clearance of the bottom of the shaft at 15 exact
    // cross sections, local x=-2.87 through +2.87 at 41 cm spacing.
    std::array<double,15> GapM{};
    bool operator==(const Level&) const=default;
};
struct Seat
{
    Patch Ground;
    std::array<Level,4> LOD;
    bool operator==(const Seat&) const=default;
};

namespace Hull205
{
struct Node {int X,Y,Z;};
#include "WindfallHull.inl"

inline bool Merge(Level& level,double lo,double hi)
{
    // The projection of each contacting convex fragment is an interval.
    if (hi<=lo) return true;
    auto& spans=level.Ranges;
    unsigned i=0;
    while (i<level.Count && spans[i].End<lo-1.e-9) ++i;
    unsigned j=i;
    while (j<level.Count && spans[j].Start<=hi+1.e-9)
    {
        lo=std::min(lo,spans[j].Start);
        hi=std::max(hi,spans[j].End);
        ++j;
    }
    if (i==j)
    {
        if (level.Count>=spans.size()) return false;
        for (unsigned k=level.Count;k>i;--k) spans[k]=spans[k-1];
        ++level.Count;
    }
    else
    {
        for (unsigned k=j;k<level.Count;++k) spans[i+1+k-j]=spans[k];
        level.Count-=j-i-1;
    }
    spans[i]={lo,hi};
    return true;
}

template<std::size_t Nodes,std::size_t Indices>
inline bool Measure(const Valley::World& w,double x,double y,double z,double dx,double dy,double scale,
                    const Node (&points)[Nodes],const unsigned short (&index)[Indices],unsigned bole,Level& out)
{
    static_assert(Indices%3==0 && Nodes<=512);
    std::array<Support::Point,Nodes> transformed;
    for (std::size_t i=0;i<Nodes;++i)
    {
        const auto& v=points[i];
        transformed[i]={x+scale*1.e-6*(dx*v.X-dy*v.Y),y+scale*1.e-6*(dy*v.X+dx*v.Y),z+scale*1.e-6*v.Z};
    }
    out.GapM.fill(1.e6);
    for (std::size_t i=0;i<Indices;i+=3)
    {
        const auto a=transformed[index[i]],b=transformed[index[i+1]],c=transformed[index[i+2]];
        const bool shaft=i<3*bole;
        const bool valid=Support::Faces(w,std::min({a.X,b.X,c.X}),std::min({a.Y,b.Y,c.Y}),
            std::max({a.X,b.X,c.X}),std::max({a.Y,b.Y,c.Y}),[&](const Support::Face& f)
        {
            return Support::Clip(f,std::array<Support::Point,3>{a,b,c},[&](const auto& poly,int n)
            {
                double lo=4.,hi=-4.;
                const auto include=[&](double u){lo=std::min(lo,u); hi=std::max(hi,u);};
                const auto local=[&](const auto& p){return ((p.X-x)*dx+(p.Y-y)*dy)/scale;};
                const auto gap=[&](const auto& p){return p.Z-f.Height(p.X,p.Y);};
                double u=local(poly[n-1]),g=gap(poly[n-1]);
                for (int j=0;j<n;++j)
                {
                    const double v=local(poly[j]),h=gap(poly[j]);
                    out.MaxBurialM=std::max(out.MaxBurialM,-h);
                    if (shaft)
                    {
                        if (h<=0.) include(v);
                        if ((g<0.)!=(h<0.)) include(u+(v-u)*g/(g-h));
                        // At fixed local X, the least gap lies at a clipped
                        // edge. Splinters can penetrate but cannot bear load.
                        for (int k=0;k<15;++k)
                        {
                            const double s=(k-7)*.41;
                            if (s<std::min(u,v) || s>std::max(u,v)) continue;
                            const double delta=u==v ? std::min(g,h) : g+(h-g)*(s-u)/(v-u);
                            out.GapM[k]=std::min(out.GapM[k],delta);
                        }
                    }
                    u=v; g=h;
                }
                return Merge(out,lo,hi);
            });
        });
        if (!valid) return false;
    }
    for (double g:out.GapM) if (!(std::abs(g)<1.)) return false;
    constexpr double end=2.935;
    double last=-end;
    bool butt=false,tip=false;
    for (unsigned j=0;j<out.Count;++j)
    {
        const auto& r=out.Ranges[j];
        const double lo=std::max(-end,r.Start),hi=std::min(end,r.End);
        if (hi<=lo) continue;
        out.LongestFreeM=std::max(out.LongestFreeM,(lo-last)*scale);
        out.ContactM+=(hi-lo)*scale;
        last=hi;
        butt|=lo< -end/3.;
        tip|=hi>end/3.;
    }
    out.LongestFreeM=std::max(out.LongestFreeM,(end-last)*scale);
    return butt && tip;
}
}

// Arbor 205 rev 1. Yaw only, radians. Caller verifies asset rev, all masks,
// actual post-carve dry support and collision. No support from branches,
// rolled poses, neighbouring rocks or any implied change to the bank.
inline std::optional<Seat> Fit205(const Valley::World& w,double x,double y,double yawRad,
                                  double scale,double pivotZ,bool wholeDry)
{
    constexpr auto form=*Verdant::Arbor::Stand::Find(205);
    static_assert(form.RootM==3.27 && form.ReliefM==.08 && form.MaxGrade==.16);
    if (!wholeDry || !(std::isfinite(yawRad) && scale>=form.MinScale && scale<=form.MaxScale)) return {};
    const auto ground=Footprint(w,x,y,form.RootM*scale);
    if (!ground || !(std::abs(pivotZ-ground->Z)<=1.e-6 && ground->Grade<=form.MaxGrade &&
        std::max(ground->Above,ground->Below)<=form.ReliefM*scale)) return {};
    Seat seat{*ground,{}};
    const double dx=std::cos(yawRad),dy=std::sin(yawRad);
    const auto measure=[&](int i,const auto& v,const auto& f,unsigned n)
    {
        return Hull205::Measure(w,x,y,pivotZ,dx,dy,scale,v,f,n,seat.LOD[i]);
    };
    using namespace Hull205;
    if (!measure(0,V0,F0,Bole0) || !measure(1,V1,F1,Bole1) ||
        !measure(2,V2,F2,Bole2) || !measure(3,V3,F3,Bole3)) return {};
    return seat;
}
}
