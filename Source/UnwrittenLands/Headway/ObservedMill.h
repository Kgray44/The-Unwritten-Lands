#pragma once
#include "Curiosities.h"
#if __has_include("../Echoes/MillHistory.h")
#include "../Echoes/MillHistory.h"
#else
#include "UnwrittenLands/Echoes/MillHistory.h"
#endif

// Optional joint leaf. Include only in the owner's delivery callback or a
// paired test. A reference is valid just for the synchronous lookup. The
// owner resolves both the pinned History and committed Sighting, never the UI.
namespace Headway
{
struct ObservedMill
{
    const Echoes::History& History;
    const Echoes::Sighting& Receipt;
    std::optional<Observation> operator()(const std::string& Id,const Scope& Who) const
    {
        return Echoes::Observation<Observation>(History,Receipt,Id,Who);
    }
};
}
