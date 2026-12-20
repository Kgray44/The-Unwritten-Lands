#pragma once
#include "ProvinceGround.h"

namespace Terra::Province::Upper
{
// Read only. Core owns all water. For each touched triangle the caller
// supplies an affine upper bound that dominates EVERY intersecting stage,
// including overlapping reaches, flood and waves over the whole face.
// Independent vertex samples alone cannot certify a curved interior.
// A constant maximum over the triangle is admissible. Unknown is nullopt.
struct Key
{
    std::uint64_t Layout,Terrain,Surface,Water;
    bool operator==(const Key&) const=default;
    bool Matches(const Ground& g) const
    {
        return g.Valid() && Surface && Water && Layout==g.ChartSignature() && Terrain==g.Digest();
    }
};
struct Envelope
{
    Key Source;
    Triangle Bed;
    std::array<double,3> HighM;
};
struct Limit
{
    Key Source{};
    Triangle Limiting{};
    double GapM=1.e6,MaxGrade=0.;
    int Faces=0;
    bool Dry(Key now,double clearance) const
    {
        return now==Source && Faces>0 && clearance>=0. && GapM>clearance;
    }
};

namespace Private
{
template<class Read>
bool Add(Limit& out,const Ground& g,double x,double y,double radius,const Read& read)
{
    return Contacts::UnitDisc(Half,x,y,radius,[&](int u,int v,int d,const Contacts::Clip& clip){
        const auto t=g.Face(u+.25*d,v+.25*d);
        if (!t || t->X!=u || t->Y!=v || t->Step!=d) return false;
        const std::optional<Envelope> e=read(out.Source,*t);
        if (!e || e->Source!=out.Source || e->Bed!=*t) return false;
        const auto& h=e->HighM;
        for (double z:h) if (!(std::abs(z)<=512.)) return false;
        const double gap=clip.Range(t->A-h[0],t->B-h[1],t->C-h[2]).Lo;
        if (gap<out.GapM) {out.GapM=gap;out.Limiting=*t;}
        out.MaxGrade=std::max(out.MaxGrade,std::hypot(t->B-t->A,t->C-t->A));
        ++out.Faces;
        return true;
    });
}
}

// Exact over a closed circular footprint on the unchanged 1 m mesh.
// A revised face, missing upstream coverage or stale revision vetoes
// the result. The read callback must also reject any replaced parent.
template<class Read,class Current>
std::optional<Limit> Disc(const Ground& g,Key k,double x,double y,double r,
    const Read& read,const Current& current)
{
    Limit out{};
    out.Source=k;
    if (!k.Matches(g) || current(k)!=true || !Private::Add(out,g,x,y,r,read) ||
        current(k)!=true) return {};
    return out;
}

// Conservative across a swept circular support. End caps are separate.
// Every interior rectangle fits inside its enclosing disc. Extra coverage
// at either edge may veto a candidate but cannot omit a wet sliver.
template<class Read,class Current>
std::optional<Limit> Sweep(const Ground& g,Key k,double ax,double ay,double bx,double by,double r,
    const Read& read,const Current& current)
{
    const double dx=bx-ax,dy=by-ay,length=std::hypot(dx,dy);
    if (!k.Matches(g) || !(length>0. && length<=16. && r>0. && r<=7.99) || current(k)!=true) return {};
    Limit out{};
    out.Source=k;
    const int n=int(std::ceil(length*4.));
    const double cover=std::hypot(r,.5*length/n);
    if (!Private::Add(out,g,ax,ay,r,read) || !Private::Add(out,g,bx,by,r,read)) return {};
    for (int i=0;i<n;++i)
    {
        const double s=(i+.5)/n;
        if (!Private::Add(out,g,ax+s*dx,ay+s*dy,cover,read)) return {};
    }
    if (current(k)!=true) return {};
    return out;
}
}
