#pragma once
#include "Stand.h"

namespace Verdant::Arbor::Hillside
{
// A28 only. Additional 101s on independently screened terrain. Check
// every intersecting triangle over RootM * Scale around the true pivot.
// Upright, yaw-only and uniform. Never relax the control's admission.
// Without this mesh, omit the new slope grant and its proxy together.
inline constexpr auto Spire=[] {
    auto F=*Stand::Find(101);
    F.MaxGrade=.52;
    F.ReliefM=.598;
    return F;
}();
static_assert(Spire.RootM==1.15 && Spire.TrunkRadiusM==.16 && Spire.TrunkHeightM==4.67);
inline constexpr char Mesh[]="SM_Hillside_Spire";
inline constexpr char Material[]="MI_RedSpruceC_Spire";
inline constexpr std::uint32_t Triangles[4]={22363,6301,2275,436};

constexpr const Stand::Profile* Find(std::uint32_t Code)
{
    return Code==101 ? &Spire : nullptr;
}
}
