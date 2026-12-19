#pragma once
#include "Regional.h"
#include "Neighbourhood.h"

namespace Verdant::Ecoregions::Regional
{
// Borrow for a single Litter::Grid::Next row. Identity and invalidation
// remain with the original canopy. Never feed this copy into growth.
struct LitterView
{
    const Biosphere::Woodland::Canopy& Trees;
    const Profiles& ProfileSet;
    bool Grouped=false;
    std::uint64_t Snapshot() const { return Trees.Snapshot(); }
    bool Current(const Terra::Valley::World& W) const { return Trees.Current(W); }

    std::optional<Ground> At(const Terra::Valley::World& W,double X,double Y) const
    {
        auto G=Trees.At(W,X,Y);
        if (!G || !(G->Moss>0. || G->Leaves>0. || G->Needles>0.)) return G;
        const auto S=W.At(X,Y);
        if (!S) return {};
        if (S->ElevationM<=0.) return G;
        const auto C=Grouped ? Neighbourhood(W,X,Y,*S,std::nullopt,ProfileSet) :
            Sample(W,X,Y,*S,std::nullopt,ProfileSet);
        if (!C) return {};
        auto Out=Deposits(*C,*G,S->Bedrock);
        // The accepted RGBA texture samples needles, leaves, moss and
        // disturbance. Express retained duff through existing litter only,
        // keeping broadleaf/needle and maple/birch proportions intact.
        const double Space=std::max(0.,1.-G->Needles-G->Leaves);
        double Retention=1.8*(Out.Duff-G->Duff);
        if (Grouped)
        {
            Retention+=.64*C->Litter*C->Age*(1.-C->Exposure);
            Out.Moss+=.72*C->Moss*Out.Moss*(1.-Out.Moss);
        }
        const double Gain=1.+std::min(1.,Retention)*Space;
        Out.Maple*=Gain;
        Out.Birch*=Gain;
        Out.Leaves=Out.Maple+Out.Birch;
        Out.Needles*=Gain;
        return Out;
    }
};
}
