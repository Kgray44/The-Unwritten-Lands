#pragma once
#include "../../Source/UnwrittenLands/Landscape/SpruceFrame.h"
#include "../../Source/UnwrittenLands/Verdant/Arbor/TreeGeometry.h"
#include <cstdio>

// Optional portable survey only. Call once per frozen tile, never on the
// rendering path. Compare the rest surface to the retained nominal trunk
// at 158 cm above its supported base, not to a measured player capsule.
namespace Living::HeroGaps
{
namespace S=SpruceFrame;
namespace I=S::I;
namespace F=S::F;
namespace M=S::M;
using Rays=std::array<double,72>;
using Point=std::array<double,3>;

inline bool Slice(const S::Basis& frame,const M::Mesh& mesh,Rays& rays)
{
    constexpr unsigned counts[]={20,10,7,4};
    if (mesh.Lod>=4 || !mesh.Id || !mesh.Key) return false;
    const unsigned sides=counts[mesh.Lod],stride=sides+1;
    const auto centre=frame.Point(4.,-2.,158./frame.Scale);
    const auto pack=[&](const M::Vertex& v)
    {
        const auto p=frame.Point(v.X,v.Y,v.Z);
        // Positions in FDynamicMeshVertex are floats in the signed cell.
        // Keep the original double-precision proxy and terrain datum.
        return Point{double(float(p[0]))-centre[0],double(float(p[1]))-centre[1],
                     double(float(p[2]))-centre[2]};
    };
    // AxisWood emits the trunk first. Refuse a change in ring topology.
    std::array<Point,42> ring{};
    unsigned row=0;
    for (;row<16;++row)
    {
        if ((row+1)*stride>mesh.Vertices.size()) return false;
        const unsigned first=row*stride;
        for (unsigned j=0;j<stride;++j)
        {
            const auto& v=mesh.Vertices[first+j];
            if (v.A!=0.f || v.Z!=mesh.Vertices[first].Z) return false;
            ring[(row%2)*stride+j]=pack(v);
        }
        const auto& a=ring[(row%2)*stride];
        const auto& b=ring[(row%2)*stride+sides];
        if (!(std::hypot(a[0]-b[0],a[1]-b[1])<.001) ||
            (row && !(a[2]>ring[((row+1)%2)*stride][2]))) return false;
        if (a[2]>0.) break;
    }
    if (row==0 || row>=16 || row*6*sides>mesh.Indices.size()) return false;
    struct Line {Point A,B;};
    std::array<Line,40> lines{};
    unsigned n=0;
    for (unsigned i=(row-1)*6*sides;i<row*6*sides;i+=3)
    {
        Point triangle[3],cuts[2];
        for (unsigned j=0;j<3;++j)
        {
            const unsigned idx=mesh.Indices[i+j];
            if (idx<(row-1)*stride || idx>=(row+1)*stride) return false;
            triangle[j]=ring[idx%(2*stride)];
        }
        unsigned hits=0;
        for (unsigned j=0;j<3;++j)
        {
            const auto& a=triangle[j];
            const auto& b=triangle[(j+1)%3];
            if ((a[2]>0.)==(b[2]>0.)) continue;
            const double t=a[2]/(a[2]-b[2]);
            cuts[hits++]={a[0]+t*(b[0]-a[0]),a[1]+t*(b[1]-a[1]),0.};
        }
        if (hits!=2) return false;
        lines[n++]={cuts[0],cuts[1]};
    }
    for (unsigned j=0;j<rays.size();++j)
    {
        const double angle=frame.Radians+6.283185307179586*(j+.173)/rays.size();
        const double x=std::cos(angle),y=std::sin(angle);
        unsigned hits=0;
        for (unsigned i=0;i<n;++i)
        {
            const auto& [a,b]=lines[i];
            const double u=x*a[1]-y*a[0],v=x*b[1]-y*b[0];
            if ((u<=0.)==(v<=0.)) continue;
            const double t=u/(u-v);
            const double r=x*(a[0]+t*(b[0]-a[0]))+y*(a[1]+t*(b[1]-a[1]));
            if (r>0.) {rays[j]=r;++hits;}
        }
        if (hits!=1 || !std::isfinite(rays[j])) return false;
    }
    return true;
}

struct Report
{
    double In[4]{},Out[4]{},Jump[3]{};
    void Print(const F::Ticket& k,const F::Row& r,S::U64 key) const
    {
        const auto& t=r.Tree;
        std::printf("HERO_GAPS seed=%u ecology=%llu id=%llu key=%llu form=%u "
            "x=%.17g y=%.17g z=%.17g scale=%.17g yaw=%.17g eye_cm=158 rays=288 "
            "in_cm=%.5f,%.5f,%.5f,%.5f out_cm=%.5f,%.5f,%.5f,%.5f jump_cm=%.5f,%.5f,%.5f\n",
            unsigned(k.Seed),static_cast<unsigned long long>(k.Ecology),static_cast<unsigned long long>(t.Id),
            static_cast<unsigned long long>(key),unsigned(t.Form),t.X,t.Y,t.Z,t.Scale,t.Yaw,
            In[0],In[1],In[2],In[3],Out[0],Out[1],Out[2],Out[3],Jump[0],Jump[1],Jump[2]);
    }
};

// Consume meshes already verified and built by a survey. No second
// emission. A broken or partial sequence never publishes a report.
class Series
{
    Report Data{};
    Rays Previous{};
    S::U64 Id{},Key{};
    Point At{};
    double Scale{},Yaw{};
    unsigned Next{};
public:
    bool Read(const F::Row& r,S::U64 key,const M::Mesh& tree)
    {
        const auto& t=r.Tree;
        const unsigned lod=Next;
        Next=5;
        if (!t.Id || !key || !r.Solid || !(t.Scale>=.90 && t.Scale<=1.06) ||
            !(std::abs(t.X)<=1024. && std::abs(t.Y)<=1024. && std::abs(t.Z)<=512. &&
              t.Yaw>=0. && t.Yaw<360.) || lod>=4 || tree.Lod!=lod ||
            tree.Id!=t.Id || tree.Key!=key) return false;
        if (!lod)
        {
            Id=t.Id; Key=key; At={t.X,t.Y,t.Z}; Scale=t.Scale; Yaw=t.Yaw;
        }
        if (t.Id!=Id || key!=Key || At!=Point{t.X,t.Y,t.Z} || Scale!=t.Scale || Yaw!=t.Yaw)
            return false;
        const S::Basis frame(r,key,int(std::floor(t.X/16.)),int(std::floor(t.Y/16.)));
        Rays current{};
        if (!Slice(frame,tree,current)) return false;
        for (unsigned i=0;i<current.size();++i)
        {
            const double diff=current[i]-16.*t.Scale;
            Data.In[lod]=std::max(Data.In[lod],-diff);
            Data.Out[lod]=std::max(Data.Out[lod],diff);
            if (lod) Data.Jump[lod-1]=std::max(Data.Jump[lod-1],std::abs(current[i]-Previous[i]));
        }
        Previous=current;
        Next=lod+1;
        return true;
    }
    const Report* Complete() const {return Next==4 ? &Data : nullptr;}
};

template<class Make>
inline bool Measure(const F::Row& r,S::U64 key,Make make,Report& result)
{
    Series series;
    M::Mesh tree;
    for (unsigned lod=0;lod<4;++lod)
        if (!make(lod,tree) || !series.Read(r,key,tree)) return false;
    if (!series.Complete()) return false;
    result=*series.Complete();
    return true;
}

// Ascending accepted identity, no cherry-picking by shape or grade. An
// empty eligible set is recorded separately from a failed verification.
enum class Outcome { Invalid,Empty,Measured };
template<class Source>
Outcome First(const F::Ticket& k,const Source& src,const I::Batch& b)
{
    if (!k.Valid() || k!=b.Key || !src.Current(k) || !F::Inside(b.X,b.Y) ||
        b.Rows.size()!=b.Models.size() || b.Rows.size()>F::MaxRows) return Outcome::Invalid;
    for (unsigned i=0;i<b.Rows.size();++i)
    {
        const auto& r=b.Rows[i];
        const auto& p=b.Models[i];
        if (bool(p)!=(r.Mount==F::Seat::Canopy101)) return Outcome::Invalid;
        if (!p) continue;
        Report result;
        if (!I::Verify(k,src,b,i,p->Id,p->Key) ||
            !Measure(r,p->Key,[&](unsigned l,M::Mesh& m){return M::Build(*p,l,m);},result) ||
            !src.Current(k)) return Outcome::Invalid;
        result.Print(k,r,p->Key);
        return Outcome::Measured;
    }
    return Outcome::Empty;
}
}
