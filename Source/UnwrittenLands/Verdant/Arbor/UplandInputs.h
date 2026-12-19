#pragma once

#include "DisplayInputs.h"
#include "../Biosphere/UplandStand.h"

namespace Verdant::Arbor::Pilot
{
// The connected patch has its own revision and a separate retained handle.
// A matching revision-one opening must never authorize this display.
inline bool UplandGrant(const Regional::Ticket& T,const Terra::Valley::World& Source,
    const std::array<std::uint32_t,4>& World,std::uint64_t Edits)
{
    return Regional::Upland205(T) && T.World==World && T.Edits==Edits && OriginMatches(T,Source);
}

inline bool ValidUpland(const Regional::RegionalBatch& Batch,int Registered)
{
    // Check Used and the signed manifest before taking a span over Families.
    return Registered==Batch.Physical && Regional::UplandBatch(Batch) &&
        ValidRows(Batch.Trees(),Batch.Groups(),Batch.Physical,EStandArea::Extension);
}
}
