#pragma once
#include "Underspray.h"

namespace Verdant::Arbor::LowCrown
{
// Optional SM_LowCrown_<Name>. Only change the visual tier counts on
// existing juvenile grants. Same tangent frame, bounds and class-1 MID.
inline constexpr Juvenile::Profile Forms[] = {
    Underspray::Variant(441,14771,3550,1504,686),
    Underspray::Variant(443,14381,3696,1440,682)
};

constexpr const Juvenile::Profile* Find(std::uint32_t Code)
{
    for (const auto& F:Forms) if (F.Code==Code) return &F;
    return nullptr;
}
}
