#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>

// Optical paths on already accepted BAR2 mesh links. Read an immutable
// snapshot, never a generator, bed solve, rain input or material owner.
// Positions in island metres. XY surface transport in m/s. Signed
// discharges in m3/s use the fixed downstream orientation on both arms.
namespace Driftwood::Bar
{
struct Frame
{
    std::uint64_t WorldHigh{},WorldLow{},Layout{},Terrain{},Water{};
    double Seconds{};
    bool operator==(const Frame&) const=default;
};
struct Tap
{
    // Prior names the preceding vertex only for a proven connected wet
    // strip. At the split it is zero. Rejoin can have two predecessors.
    std::uint64_t Vertex{},Prior{};
    double X{},Y{},Z{},DepthM{},U{},V{};
    bool wet() const
    {
        return Vertex && DepthM>0. && std::isfinite(DepthM) && std::isfinite(Z) &&
            std::isfinite(X) && std::isfinite(Y) && std::isfinite(std::hypot(U,V));
    }
    bool same(const Tap& p) const
    {
        return Vertex==p.Vertex && X==p.X && Y==p.Y && Z==p.Z && DepthM==p.DepthM && U==p.U && V==p.V;
    }
};
struct Row
{
    Frame Stamp;
    int MainIndex=-1,SideIndex=-1;
    Tap Main,Side;
    double Combined{},Trunk{},Branch{};
    bool shared() const {return Main.Vertex==Side.Vertex;}
};
struct Link
{
    int From{},To{};             // paired indices
    int Reach{};                 // 0, 3, or -1 for one shared link
    Tap A,B;
    double StartM{},EndM{};      // cumulative planar distance on that arm
    // On shared geometry keep the second optical distance so rejoining
    // strands need not jump straight to the shorter trunk coordinate.
    double BranchStartM{},BranchEndM{}; // side and shared links only
    double RateA{},RateB{};      // preserve both signs through a reversal
    double AlongA{},AlongB{};    // independent signed surface velocity
};
struct Axis
{
    double X,Y,U,V;
    double along(const Tap& p) const {return (p.X-X)*U+(p.Y-Y)*V;}
    double across(const Tap& p) const {return (p.Y-Y)*U-(p.X-X)*V;}
};

inline double distance(const Tap& a,const Tap& b)
{
    return std::hypot(b.X-a.X,b.Y-a.Y);
}

// Strictly increasing plan projection lets us check *all* line
// intersections by merging the two sets of knots. Checking paired
// stations alone misses crossings between unequal station spacings.
inline bool ordered(std::span<const Row> rows,int hand)
{
    const auto& a=rows.front().Main;
    const auto& b=rows.back().Main;
    const double length=distance(a,b);
    if (!(length>0. && std::isfinite(length))) return false;
    const Axis axis{a.X,a.Y,(b.X-a.X)/length,(b.Y-a.Y)/length};
    for (std::size_t i=1;i<rows.size();++i)
        if (!(axis.along(rows[i].Main)>axis.along(rows[i-1].Main) &&
              axis.along(rows[i].Side)>axis.along(rows[i-1].Side))) return false;

    std::size_t m=1,n=1;
    while (m<rows.size() && n<rows.size())
    {
        const auto& p=rows[m].Main;
        const auto& q=rows[n].Side;
        const double endA=axis.along(p),endB=axis.along(q),x=std::min(endA,endB);
        const auto y=[&](const Tap& u,const Tap& v)
        {
            const double t=(x-axis.along(u))/(axis.along(v)-axis.along(u));
            return std::lerp(axis.across(u),axis.across(v),t);
        };
        if (!(m==n && rows[m].shared()))
        {
            const double gap=hand*(y(rows[n-1].Side,q)-y(rows[m-1].Main,p));
            if (!(gap>0.)) return false;
        }
        if (endA<=endB) ++m;
        if (endB<=endA) ++n;
    }
    return m==rows.size() && n==rows.size();
}

// Ground is Terra::Province::Ground. The caller must pair the current
// full world identity with the water revision. Neither Site::Reach nor
// catchment area determines discharge, wetness or optical ownership.
template<class Ground,class Draw>
bool visit(const Ground& g,const Frame& now,std::span<const Row> rows,Draw draw)
{
    if (!g.Valid() || !(now.WorldHigh || now.WorldLow) || !now.Water || !now.Layout || !now.Terrain ||
        !(now.Seconds>=0. && std::isfinite(now.Seconds)) ||
        g.Digest()!=now.Terrain || g.ChartSignature()!=now.Layout) return false;
    const auto bar=g.Bar();
    if (!bar || (bar->Hand!=1 && bar->Hand!=-1) || bar->Split<=g.Junction(2) ||
        bar->Rejoin>=g.Mouth() || bar->Split<1 || bar->Rejoin<=bar->Split) return false;
    const auto course=g.Course(0),arm=g.Course(3);
    if (int(course.size())<=bar->Rejoin || rows.size()<4 || rows.size()>128 ||
        rows.size()!=arm.size() || int(rows.size())!=bar->Rejoin-bar->Split+1 ||
        !rows.front().shared() || !rows.back().shared()) return false;
    std::array<std::uint64_t,256> seen{};
    int count=0;
    bool apart=false,joined=false;
    for (std::size_t j=0;j<rows.size();++j)
    {
        const auto& r=rows[j];
        const int i=bar->Split+int(j);
        const double sum=r.Trunk+r.Branch;
        const double scale=std::max(1.,std::abs(r.Combined));
        if (r.Stamp!=now || r.MainIndex!=i || r.SideIndex!=int(j) ||
            course[i].StageM!=arm[j].StageM || !r.Main.wet() || !r.Side.wet() ||
            !std::isfinite(sum) || !std::isfinite(r.Combined) ||
            std::abs(sum-r.Combined)>1.e-8*scale ||
            r.Main.Prior!=(j ? rows[j-1].Main.Vertex:0) ||
            r.Side.Prior!=(j ? rows[j-1].Side.Vertex:0)) return false;
        seen[count++]=r.Main.Vertex;
        if (r.shared())
        {
            if (!r.Main.same(r.Side)) return false;
            if (apart) joined=true;
        }
        else
        {
            if (joined) return false;
            seen[count++]=r.Side.Vertex;
            apart=true;
        }
    }
    std::sort(seen.begin(),seen.begin()+count);
    if (std::adjacent_find(seen.begin(),seen.begin()+count)!=seen.begin()+count ||
        !apart || !ordered(rows,bar->Hand)) return false;
    // Validation is complete before the first callback. A rejected
    // frame never partially overwrites an existing intersection.
    double trunk=0.,branch=0.;
    for (int j=1;j<int(rows.size());++j)
    {
        const auto& a=rows[j-1];const auto& b=rows[j];
        const auto emit=[&](int armId,const Tap& p,const Tap& q,double& along,double qa,double qb)
        {
            const double d=distance(p,q),dx=(q.X-p.X)/d,dy=(q.Y-p.Y)/d;
            draw(Link{j-1,j,armId,p,q,along,along+d,armId ? branch:0.,armId ? branch+d:0.,
                      qa,qb,p.U*dx+p.V*dy,q.U*dx+q.V*dy});
            along+=d;
        };
        if (a.shared() && b.shared())
        {
            // Reset neither route distance when one material owns both.
            emit(-1,a.Main,b.Main,trunk,a.Combined,b.Combined);
            branch+=distance(a.Side,b.Side);
        }
        else
        {
            emit(0,a.Main,b.Main,trunk,a.Trunk,b.Trunk);
            emit(3,a.Side,b.Side,branch,a.Branch,b.Branch);
        }
    }
    return true;
}
}
