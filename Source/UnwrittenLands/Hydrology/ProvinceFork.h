#pragma once

#include "../Verdant/Terra/ProvinceTransfer.h"

namespace Confluence::Fork
{
// A steady discharge budget for one immutable province. Geometry alone
// cannot determine the division of incoming water, velocities or wet edges.
struct Input
{
    std::uint64_t Layout, Terrain, Revision;
    double SideShare;
};

struct Row
{
    Terra::Province::Transfer::Pair Land;
    double MainLocalM3s, SideLocalM3s;
    double MainM3s, SideM3s;
};

struct Result
{
    Input Source;
    Terra::Province::Transfer::Budget Combined;
    std::vector<Row> Rows;
};

// LocalRate(reach, station, incremental square metres) supplies each
// disjoint area's input once. Reach 3 starts at the fork, never a spring.
// At the rejoin the two rates describe inflows to ONE receiving vertex.
// Downstream readers use Combined only.
template<class LocalRate>
std::optional<Result> Route(const Terra::Province::Ground& g,Input source,const LocalRate& rate)
{
    namespace T=Terra::Province::Transfer;
    if (!g.Valid() || source.Layout!=g.ChartSignature() || source.Terrain!=g.Digest() ||
        !source.Revision || !(source.SideShare>=0. && source.SideShare<=1.)) return {};
    const auto bar=g.Bar();
    if (!bar || bar->Split<=g.Junction(2) || bar->Split>=bar->Rejoin || bar->Rejoin>=g.Mouth()) return {};
    const auto side=g.Course(3);
    if (int(side.size())!=bar->Rejoin-bar->Split+1) return {};
    std::vector<Row> rows;
    rows.reserve(side.size());
    auto budget=T::Route(g,[&](int r,int i,std::uint32_t area)->std::optional<double>
    {
        if (r!=0 || i<bar->Split || i>bar->Rejoin) return rate(r,i,area);
        const int j=i-bar->Split;
        const auto land=T::Catchment(g,j);
        if (!land || land->MainIndex!=i || land->MainM2+land->SideM2!=area) return {};
        const std::optional<double> mainQ=rate(0,i,land->MainM2);
        const std::optional<double> sideQ=rate(3,j,land->SideM2);
        if (!mainQ || !sideQ || !std::isfinite(*mainQ) || !std::isfinite(*sideQ) ||
            *mainQ<0. || *sideQ<0. || (!land->SideM2 && *sideQ!=0.)) return {};
        rows.push_back({*land,*mainQ,*sideQ,0.,0.});
        return *mainQ+*sideQ;
    });
    if (!budget || rows.size()!=side.size()) return {};
    const auto& trunk=budget->Line[0];
    const double incoming=trunk[bar->Split-1].OutM3s;
    double sideQ=incoming*source.SideShare, mainQ=incoming-sideQ;
    for (auto& row:rows)
    {
        const auto& combined=trunk[row.Land.MainIndex];
        mainQ+=row.MainLocalM3s;
        sideQ+=row.SideLocalM3s;
        const double total=mainQ+sideQ;
        if (combined.BranchM3s!=0. || !std::isfinite(total) ||
            std::abs(total-combined.OutM3s)>1.e-11*std::max(1.,total)) return {};
        row.MainM3s=mainQ;
        row.SideM3s=sideQ;
    }
    return Result{source,std::move(*budget),std::move(rows)};
}
}
