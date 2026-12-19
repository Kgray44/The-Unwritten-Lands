#pragma once
#include "StandMeshes.h"
#include "../Biosphere/Pilot.h"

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

// FPilot::Advance at 860e0ef9 issues one unedited, synchronous transaction
// per origin. A later asynchronous or persistent producer must supply its
// live grant instead of extending this pilot to additional epochs.
inline bool CurrentGrant(const Regional::Ticket& T,const Terra::Valley::World& Source,
    const std::array<std::uint32_t,4>& World,std::uint64_t Edits)
{
    const Regional::Ticket Expected{World,Source.Digest,Edits,1,1,
        Regional::Revision,Regional::ProducerOf(Source),Regional::Palette::Expanded,
        {Source.Field,8,0,0,1,1}};
    return OriginMatches(T,Source) && T==Expected;
}

enum class EStandArea { Opening, Extension };

// Consume only the contiguous, immutable batch the pilot resolved. No
// selection, reordering, new placement keys or ownership of the spans.
inline bool ValidRows(std::span<const Regional::Tree> Trees,
    std::span<const Regional::PilotGroup> Groups,int Physical,EStandArea Area=EStandArea::Opening)
{
    const bool Extra=Area==EStandArea::Extension;
    const std::size_t TileCount=Extra ? Regional::ExtensionTiles : Regional::RouteTiles;
    if (Trees.empty() || Trees.size()>TileCount*Regional::Slots ||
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
            const bool Opening=Tree.X>=0. && Tree.X<144. && Tree.Y>=-48. && Tree.Y<48.;
            if (Tree.Form!=G.Form || Tree.Class!=P->Class || Tree.Intent!=P->Intent ||
                Tree.Id<=LastId || Tree.Id!=Regional::TrunkId(Tree.I,Tree.J) ||
                (Extra ? Opening || !Regional::ExtensionPoint(Tree.X,Tree.Y) : !Opening) ||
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

inline bool ValidBatch(const Regional::PilotBatch& Batch,EStandArea Area)
{
    const bool Extra=Area==EStandArea::Extension;
    if (Batch.IsExtension()!=Extra) return false;
    if (Extra && (Batch.Input.TerrainRevision!=Regional::EastCove || Batch.Input.Terrain!=0x13780f7cu ||
        Batch.Input.Edits!=1 || Batch.Input.Tile.Field.Seed!=1166))
        return false;
    return ValidRows(Batch.Trees(),Batch.Groups(),Batch.Physical,Area);
}
}
