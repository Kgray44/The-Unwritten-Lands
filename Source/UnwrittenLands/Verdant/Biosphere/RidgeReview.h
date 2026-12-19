#pragma once
#include "Lineage.h"
#include <cstdint>

namespace Verdant::Biosphere::Lineage
{
// No ordinary waymark can mint this ticket. The editor owner gives it
// to one newly created GUID, never to a loaded slot, even on the same map.
inline constexpr int ReviewSchema=-14201;
struct Receipt
{
    unsigned Original{},Total{},Physical{},Slopes{};
    std::uint64_t Display{},Canopy{};
    bool operator==(const Receipt&) const=default;
};

// A zero packet permits a dry assembly for measurement, never a carrier.
// Replace only with a reviewed, paired portable/native result for this
// exact edition after the full root, packing and traversal qualification.
inline constexpr Receipt Qualified{};

inline bool Authorizes(const Receipt& actual)
{
    return actual.Original && actual.Total>actual.Original && actual.Physical &&
        actual.Physical<=actual.Total && actual.Slopes && actual.Slopes<=actual.Physical &&
        actual.Display && actual.Canopy && actual==Qualified;
}
}
