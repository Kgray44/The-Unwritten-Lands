#pragma once
#include "Bankwood.h"
#include <string_view>

// A107. Separate review of slope 202 only. No shallow Vault, Bower or
// alternative spruce assignment. Keep the original physics and roster.
// The original A103 directional projections do not qualify this mesh.
namespace Verdant::Arbor::Hillside
{
inline constexpr BankMesh SugarLift{
    BankProfile(202),"SM_SugarLift_Vault","MI_SugarMaple_Vault",{26531,7561,2627,518}
};
static_assert([](){
    const auto& parent=*BankFor(202);
    if (std::string_view(parent.Mesh)!="SM_Bankwood_Vault" ||
        std::string_view(parent.Material)!=SugarLift.Material) return false;
    for(unsigned i=0;i<4;++i)
        if(parent.Triangles[i]!=SugarLift.Triangles[i]) return false;
    return true;
}());

// Canonical seat key only after the host validates the actual display.
constexpr const char* SugarLiftParent(std::string_view actual)
{
    return actual==SugarLift.Mesh ? BankFor(202)->Mesh : nullptr;
}
}
