#pragma once
#include "BarFlow.h"
#include "../Hydrology/ProvinceFork.h"

// Optional inspection of a steady Core budget alongside a separately
// accepted wet frame. This is NOT the live signed hydraulic feed.
// Never synthesize a Tap from a design station or from m3/s.
namespace Driftwood::Bar
{
struct WetPair
{
    Frame Stamp;
    int MainIndex=-1,SideIndex=-1;
    Tap Main,Side;
};
struct ForkView
{
    Confluence::Fork::Input Budget;
    std::span<const Row> Pairs; // borrowed until inspectFork's callback returns
};

// A caller must explicitly associate this particular forcing revision
// with the frame. Revision and Water are independent counters. Keep the
// budget identity in the result even when the optical map is unchanged.
template<class Inspect>
bool inspectFork(const Terra::Province::Ground& g,const Frame& now,
                 const Confluence::Fork::Input& expected,const Confluence::Fork::Result& budget,
                 std::span<const WetPair> wet,Inspect inspect)
{
    namespace T=Terra::Province::Transfer;
    const auto& key=budget.Source;
    const auto& combined=budget.Combined;
    if (!g.Valid() || key.Layout!=now.Layout || key.Terrain!=now.Terrain ||
        key.Layout!=expected.Layout || key.Terrain!=expected.Terrain ||
        !key.Revision || key.Revision!=expected.Revision || key.SideShare!=expected.SideShare ||
        !(key.SideShare>=0. && key.SideShare<=1.) ||
        combined.Layout!=key.Layout || combined.Terrain!=key.Terrain ||
        wet.size()<4 || wet.size()>128 || wet.size()!=budget.Rows.size()) return false;

    const auto form=g.Bar();
    const auto& trunk=combined.Line[0];
    if (!form || form->Split<1 || form->Split<=g.Junction(2) || form->Rejoin>=g.Mouth() ||
        form->Rejoin<=form->Split || int(wet.size())!=form->Rejoin-form->Split+1 ||
        g.Course(3).size()!=wet.size() || g.Course(0).size()!=trunk.size() ||
        std::size_t(form->Rejoin)>=trunk.size()) return false;

    const auto agrees=[](double a,double b)
    {
        return a>=0. && b>=0. && std::isfinite(a) && std::isfinite(b) &&
            std::abs(a-b)<=1.e-11*std::max(1.,std::max(a,b));
    };
    std::array<Row,128> paired{};
    for (std::size_t j=0;j<wet.size();++j)
    {
        const auto land=T::Catchment(g,int(j));
        const auto& q=budget.Rows[j];
        const auto& w=wet[j];
        if (!land || land->MainIndex!=w.MainIndex || land->SideIndex!=w.SideIndex ||
            q.Land.MainIndex!=w.MainIndex || q.Land.SideIndex!=w.SideIndex ||
            q.Land.MainM2!=land->MainM2 || q.Land.SideM2!=land->SideM2) return false;
        const auto& total=trunk[land->MainIndex];
        if (total.BranchM3s!=0. || total.LocalM2!=land->MainM2+land->SideM2 ||
            !(q.MainM3s>=0. && q.SideM3s>=0. && q.MainLocalM3s>=0. && q.SideLocalM3s>=0.) ||
            (!land->SideM2 && q.SideLocalM3s!=0.) ||
            !agrees(q.MainLocalM3s+q.SideLocalM3s,total.LocalM3s) ||
            !agrees(q.MainM3s+q.SideM3s,total.OutM3s)) return false;
        // Detect swapped arms even if the per-row sum remains identical.
        // Use the two reported inflows directly, never route the water again.
        const double upstream=trunk[land->MainIndex-1].OutM3s;
        const double side=j ? budget.Rows[j-1].SideM3s:upstream*key.SideShare;
        const double main=j ? budget.Rows[j-1].MainM3s:upstream-side;
        if (!agrees(main+side,upstream) || !agrees(main+q.MainLocalM3s,q.MainM3s) ||
            !agrees(side+q.SideLocalM3s,q.SideM3s)) return false;
        paired[j]={w.Stamp,w.MainIndex,w.SideIndex,w.Main,w.Side,total.OutM3s,q.MainM3s,q.SideM3s};
    }

    const std::span<const Row> rows{paired.data(),wet.size()};
    if (!visit(g,now,rows,[](const Link&){})) return false;
    inspect(ForkView{key,rows});
    return true;
}
}
