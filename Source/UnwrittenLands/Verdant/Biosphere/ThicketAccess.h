#pragma once
#include "ProvinceThickets.h"
#include "ForestPacking.h"

namespace Verdant::Biosphere::ForestTiles::Thickets
{
// Read(k,i,j) returns a completed immutable span of *accepted* shoots,
// including an explicit empty span for a known empty tile. A family can
// have its centre across the tile edge. Ownership follows each pivot.
inline constexpr double LargestHoldM=1.48*1.06+GuardM;

template<class Reader,class Visit>
bool Within(const Key& key,double x,double y,double reach,const Reader& read,Visit&& visit)
{
    if (!key.Valid() || !(std::abs(x)<=1024. && std::abs(y)<=1024. &&
        reach>=0. && reach<=16.)) return false;
    const auto tile=[](double a){return int(std::floor(a/TileM));};
    for (int j=std::max(-Extent,tile(y-reach));j<=std::min(Extent-1,tile(y+reach));++j)
    for (int i=std::max(-Extent,tile(x-reach));i<=std::min(Extent-1,tile(x+reach));++i)
    {
        const auto rows=read(key,i,j);
        if (!rows || rows->size()>MaxRows) return false;
        for (const auto& p:*rows)
            if (std::hypot(x-p.Tree.X,y-p.Tree.Y)<=reach) visit(p);
    }
    return true;
}

template<class Reader>
std::optional<bool> Occupied(const Key& key,double x,double y,double r,const Reader& read)
{
    if (!(r>0. && r<=8. && std::abs(x)+r<=1024. && std::abs(y)+r<=1024.)) return {};
    bool hit=false;
    if (!Within(key,x,y,r+LargestHoldM,read,[&](const Shoot& p)
    {
        if (std::hypot(x-p.Tree.X,y-p.Tree.Y)<=r+p.HoldM()) hit=true;
    })) return {};
    return hit;
}

// Check an entire tile before any group is handed out. Read neighbouring
// manifests directly. No dependency on which batches are already visible.
template<class Reader>
bool Complete(const Key& key,int x,int y,const Reader& read)
{
    if (!key.Valid() || !Inside(x,y)) return false;
    const auto rows=read(key,x,y);
    if (!rows || rows->size()>MaxRows) return false;
    std::uint64_t prev=0;
    for (const auto& a:*rows)
    {
        const auto& p=a.Tree;
        const auto family=p.Id>>3;
        const auto form=Pocket::Form(p.Form);
        if (p.Id<=prev || (p.Id>>32)!=key.Forest.Seed || ((p.Id>>24)&255u)!=0x52 ||
            (p.Id&0xffffffu)>=(256u*256u*8u) || (p.Id&7u)!=a.Ordinal || a.Ordinal>=Attempts ||
            a.Count<2 || a.Count>Attempts || !(p.Scale>=.90 && p.Scale<=1.06 && form.Root>0.) ||
            std::floor(p.X/TileM)!=x || std::floor(p.Y/TileM)!=y || !std::isfinite(p.Z+p.Yaw) ||
            a.RootM!=form.Root*p.Scale || a.SweepM!=form.Radius*p.Scale ||
            a.LowM!=p.Z-form.Depth*p.Scale || a.HighM!=p.Z+form.Height*p.Scale) return false;
        prev=p.Id;
        bool bad=false;
        unsigned seen=0,count=0;
        if (!Within(key,p.X,p.Y,2.*Pocket::Reach+1.e-8,read,[&](const Shoot& b)
        {
            if (b.Tree.Id!=p.Id && Pocket::Touch(a,b)) bad=true;
            if ((b.Tree.Id>>3)!=family) return;
            if (b.Ordinal>=Attempts || (b.Tree.Id&7u)!=b.Ordinal || b.Count!=a.Count ||
                (seen&(1u<<b.Ordinal))) {bad=true;return;}
            seen|=1u<<b.Ordinal;
            ++count;
        }) || bad || count!=a.Count || !(seen&1u) || !(seen&(1u<<a.Ordinal))) return false;
    }
    return true;
}

struct Measurement
{
    std::uint64_t Id;
    unsigned Code;
    Registered::Frame Visual;
    bool HasBody;
};

// Read back the registered mesh axes, using the actual pivot. A false
// result withdraws this whole group. Test against every retained adult
// and prior right with the guard intact. Complete() already proves the
// planned peer separations, guarded at both ends by 24 mm.
template<class Source,class Adults,class Rights>
bool Validate(const Key& key,const Source& src,const Adults& read,const Rights& rights,
              const Shoot& a,const Measurement& m)
{
    const auto& t=a.Tree;
    const auto form=Pocket::Form(t.Form);
    if (!key.Valid() || !src.Current(key.Forest) || !rights.Current(key) ||
        t.Id!=m.Id || t.Form!=m.Code || m.HasBody || !(form.Root>0.) ||
        !Registered::Fits(t,m.Visual,a.SweepM,form.Height*t.Scale)) return false;
    const auto& p=m.Visual.Pivot;
    const auto root=src.Footprint(p.X,p.Y,a.RootM+.002);
    const auto sweep=src.Footprint(p.X,p.Y,a.SweepM+.002);
    if (!root || !sweep || !Detail::Valid(*root,p.Z) || !Detail::Valid(*sweep,p.Z) ||
        root->MinSoil<.22 || root->MaxBedrock>.68 || root->MinBankM<=0. ||
        root->MinCoastM<=0. || sweep->MaxGrade>form.Grade ||
        std::max(root->RiseM,root->DropM)+.002>form.Relief*t.Scale ||
        sweep->RiseM+.002>=form.Branch*t.Scale ||
        std::hypot(p.X-src.Chart.Start.X,p.Y-src.Chart.Start.Y)<=8.+a.HoldM()) return false;
    Shoot actual=a;
    actual.Tree.X=p.X;actual.Tree.Y=p.Y;actual.Tree.Z=p.Z;
    actual.LowM=p.Z-form.Depth*t.Scale;actual.HighM=p.Z+form.Height*t.Scale;
    bool clear=true;
    if (!Nearby(key.Forest,p.X,p.Y,a.HoldM()+LargestSweepM,read,[&](const Row& adult)
    {
        if (Pocket::AdultClear(key,rights,adult,actual)!=true) clear=false;
    })) return false;
    return clear && rights.Clear(key,actual)==true && src.Current(key.Forest) && rights.Current(key);
}
}
