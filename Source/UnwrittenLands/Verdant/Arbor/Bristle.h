#pragma once
#include "Nursery.h"

namespace Verdant::Arbor::Bristle
{
// Optional SM_Bristle_SpruceSeedling. The placement profile, parent
// material, tilt allowance and terrain contact are the original 414.
inline constexpr int Triangles[4]={3545,1440,536,375};
constexpr const Nursery::Profile* Find(std::uint32_t Code)
{
    return Code==414 ? Nursery::Find(Code) : nullptr;
}
}
