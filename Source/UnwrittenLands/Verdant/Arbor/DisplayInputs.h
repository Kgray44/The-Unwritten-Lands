#pragma once
#include "StandMeshes.h"
#include "Verdant/Biosphere/Pilot.h"

namespace Verdant::Arbor::Pilot
{
namespace Regional=Verdant::Biosphere::Regional;

// Validate the producer as well as the shared v8 recipe. The same terrain
// seed can be sampled by different coastline generators.
inline bool OriginMatches(const Regional::Ticket& T,const Terra::Valley::World& Source)
{
    return T.Valid() && Source.Valid() && T.TerrainRevision==Regional::ProducerOf(Source) &&
        T.Terrain==Source.Digest && T.Tile.Uses(Source.Field);
}

// Consume only the contiguous, immutable batch the pilot resolved. No
// selection, reordering, new placement keys or ownership of the spans.
inline bool ValidRows(std::span<const Regional::Tree> Trees,
    std::span<const Regional::PilotGroup> Groups,int Physical)
{
    if (Trees.empty() || Trees.size()>Regional::RouteTiles*Regional::Slots ||
        Groups.empty() || Groups.size()>16) return false;
    int Next=0,Required=0;
    std::uint32_t LastForm=0;
    for (const auto& G : Groups)
    {
        const auto* P=Stand::Find(G.Form);
        if (!P || P->Intent==Stand::Collision::RequiresAuthority || G.Form<=LastForm ||
            G.First!=Next || G.Count<1 || G.Count>int(Trees.size())-Next) return false;
        if (P->Intent==Stand::Collision::Decorative && G.Form!=201 && G.Form!=301) return false;
        LastForm=G.Form;
        std::uint64_t LastId=0;
        for (const auto& Tree : Trees.subspan(Next,G.Count))
        {
            if (Tree.Form!=G.Form || Tree.Class!=P->Class || Tree.Intent!=P->Intent ||
                Tree.Id<=LastId || Tree.Id!=Regional::TrunkId(Tree.I,Tree.J) ||
                !(Tree.X>=0. && Tree.X<144. && Tree.Y>=-48. && Tree.Y<48.) ||
                !std::isfinite(Tree.Z) || !std::isfinite(Tree.Yaw) ||
                !(Tree.Scale>=P->MinScale && Tree.Scale<=P->MaxScale) ||
                Tree.Radius!=P->TrunkRadiusM*Tree.Scale || Tree.Height!=P->TrunkHeightM*Tree.Scale ||
                Tree.Root!=P->RootM*Tree.Scale || Tree.Crown!=P->CrownM*Tree.Scale ||
                Tree.Clearance!=P->ClearanceM*Tree.Scale || Tree.Relief!=P->ReliefM*Tree.Scale ||
                Tree.Grade!=P->MaxGrade || !(Tree.Score>0. && Tree.Score<=1.)) return false;
            LastId=Tree.Id;
            Required+=int(Tree.Intent==Stand::Collision::ExistingProxy);
        }
        Next+=G.Count;
    }
    return Next==int(Trees.size()) && Physical==Required;
}
}
