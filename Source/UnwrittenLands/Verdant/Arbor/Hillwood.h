#pragma once
#include "Hillside.h"
#include "SpireCrown.h"

namespace Verdant::Arbor::Hillside
{
// Only after Slope && Form==101. Use the original SpireFor display
// slot. Slot zero, missing growth or unavailable art retains the A28
// mesh. Never load the shallow SpireCrown mesh on a slope grant.
inline constexpr Stand::SpireCrown Hillwood[] = {
    {1,"SM_Hillwood_Mantle",{18019,5957,2117,388}},
    {2,"SM_Hillwood_Twin",{22891,6758,2462,464}}
};
}
