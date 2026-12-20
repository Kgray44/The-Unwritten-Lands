#pragma once
#include "WorkshopDrive.h"

namespace Ingenuity::Forge::Field
{
// The workshop can cycle overlapping hits. Out in the world the reticle
// has one target. Direct jacket hits take precedence over a more distant
// housing. Keep the wider aiming tolerance only against empty space.
template<class ReadPath,class Visible>
Spatial::LeadPicks::Match FrontLead(const Layout& L,Spatial::Pick Body,Vec Eye,Vec Unit,
    ReadPath Read,Visible Clear)
{
    using Matches=Spatial::LeadPicks;
    if (Body.Pin>=0 || L.Wires<=0 || L.Wires>MaxWires) return {};
    Matches Near;
    for (int I=0;I<L.Wires;++I)
    {
        Spatial::Polyline Path;
        if (Read(I,Path)) Near.Offer(L.Cables[I].Id,Path,Eye,Unit,[](Vec){return true;});
    }
    // Offer orders by miss distance, then depth and ID. Across two real
    // jackets, prefer the closer one even if the far one is centred.
    Matches::Match Best{};
    for (int I=0;I<Near.Count;++I)
    {
        const auto& M=Near.List[I];
        if (M.Gap>WireDetail::Radius)
        {
            if (Body.Item || Best.Item) break;
            if (Clear(M.PointCm)) return M;
            continue;
        }
        if ((Body.Item && M.Depth>=Body.Distance) || (Best.Item && M.Depth>=Best.Depth)) continue;
        if (Clear(M.PointCm)) Best=M;
    }
    return Best;
}
}
