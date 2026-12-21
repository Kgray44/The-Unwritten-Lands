#pragma once
#include "Bankwood.h"
#include <string_view>

// A109. Optional separate slope maple only. No change to the A107 selector.
// The host must verify the actual display before using stock seat identity.
namespace Verdant::Arbor::Hillside
{
inline constexpr BankMesh Palmate{
    BankProfile(202),"SM_Palmate_Vault","MI_SugarMaple_Vault",{26413,8017,2627,518}
};
inline constexpr std::uint32_t PalmateVertices[]{27564,10427,4202,599};
static_assert(std::string_view(BankFor(202)->Mesh)=="SM_Bankwood_Vault" &&
              std::string_view(BankFor(202)->Material)==Palmate.Material &&
              BankFor(202)->Triangles[2]==Palmate.Triangles[2] &&
              BankFor(202)->Triangles[3]==Palmate.Triangles[3]);

constexpr const char* PalmateParent(std::string_view actual)
{
    return actual==Palmate.Mesh ? BankFor(202)->Mesh : nullptr;
}
}
