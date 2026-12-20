#pragma once
#include "ProvinceGround.h"

namespace Terra::Province::Transfer
{
// Carry a Core-provided local volumetric input through the frozen station
// order. This accounting has no rain law, withdrawal, travel time or water
// state. Only the channel network participates. Sea-draining land is out.
struct Flux
{
    std::uint32_t LocalM2;
    double LocalM3s,BranchM3s,OutM3s;
};
struct Budget
{
    std::uint64_t Layout,Terrain;
    std::array<std::vector<Flux>,3> Line;
    double LocalM3s=0.;
    std::uint32_t AreaM2=0;
};

// For the split reach only. Both areas are incremental, in square metres.
// Route() carries the combined budget. Partition that budget once, without
// adding another source or counting the earlier tributaries a second time.
struct Pair
{
    int MainIndex,SideIndex;
    std::uint32_t MainM2,SideM2;
};
inline std::optional<Pair> Catchment(const Ground& g,int j)
{
    const auto form=g.Bar();
    const auto a=g.Course(0),b=g.Course(3);
    if (!form || form->Split<=g.Junction(2) || form->Rejoin>=g.Mouth() ||
        int(b.size())!=form->Rejoin-form->Split+1 || j<0 || j>=int(b.size())) return {};
    const int i=form->Split+j;
    const auto previous=j?b[j-1].AreaM2:0u;
    if (a[i].StageM!=b[j].StageM || a[i].AreaM2<a[i-1].AreaM2 || b[j].AreaM2<previous) return {};
    const auto total=a[i].AreaM2-a[i-1].AreaM2,side=b[j].AreaM2-previous;
    if (side>total) return {};
    return Pair{i,j,total-side,side};
}

template<class LocalRate>
inline std::optional<Budget> Route(const Ground& g,const LocalRate& localRate)
{
    if (!g.Valid() || !(g.Junction(1)>0 && g.Junction(2)>g.Junction(1) &&
        g.Mouth()>g.Junction(2) && g.Mouth()<int(g.Course(0).size()))) return {};
    Budget out{g.ChartSignature(),g.Digest(),{}};
    for (int r:{1,2,0})
    {
        const auto arm=g.Course(r);
        if (arm.empty()) return {};
        auto& line=out.Line[r];
        line.reserve(arm.size());
        for (int j=0;j<int(arm.size());++j)
        {
            const auto& s=arm[j];
            const int branch=r?0:j==g.Junction(1)?1:j==g.Junction(2)?2:0;
            if (branch)
            {
                const auto& t=g.Course(branch).back();
                if (s.X!=t.X || s.Y!=t.Y || s.StageM!=t.StageM || s.DepthM!=t.DepthM ||
                    s.HalfWidthM!=t.HalfWidthM) return {};
            }
            const auto prior=j?arm[j-1].AreaM2:0u;
            const auto incoming=branch?g.Course(branch).back().AreaM2:0u;
            if (s.AreaM2<prior || s.AreaM2-prior<incoming) return {};
            const std::uint32_t local=s.AreaM2-prior-incoming;
            if (local>g.Stats().RiverM2-out.AreaM2) return {};
            const std::optional<double> q=localRate(r,j,local);
            if (!q || !std::isfinite(*q) || *q<0.) return {};
            const double merge=branch?out.Line[branch].back().OutM3s:0.;
            const double flow=(j?line.back().OutM3s:0.)+merge+*q;
            if (!std::isfinite(flow)) return {};
            line.push_back({local,*q,merge,flow});
            out.AreaM2+=local;
            out.LocalM3s+=*q;
        }
    }
    const double sent=out.Line[0].back().OutM3s;
    const double scale=std::max(1.,std::max(out.LocalM3s,sent));
    if (out.AreaM2!=g.Stats().RiverM2 || !std::isfinite(out.LocalM3s) ||
        std::abs(sent-out.LocalM3s)>1.e-11*scale) return {};
    return out;
}
}
