#pragma once
#include "Scaffold.h"
#include <string_view>

// A111. Optional entire 11203 display only. Keep A34's grade limits,
// physical support, original radial bands and A34 seats. Do not reuse
// the original directional competition planes for this changed art.
namespace Verdant::Arbor::Hillside
{
inline constexpr BankMesh Shoulder = [] {
    auto m=ScaffoldReach;
    m.Mesh="SM_Shoulder_Reach";
    return m;
}();
static_assert(std::string_view(ScaffoldReach.Mesh)=="SM_Scaffold_Reach" &&
              std::string_view(Shoulder.Material)=="MI_SugarMaple_Reach" &&
              Shoulder.Limits.Code==203 && Shoulder.Triangles[0]==25959 &&
              Shoulder.Triangles[1]==6525 && Shoulder.Triangles[2]==2277 &&
              Shoulder.Triangles[3]==464);

// Host checks the full registered binding before canonicalizing seats.
constexpr const char* ShoulderParent(std::string_view actual)
{
    return actual==Shoulder.Mesh ? ScaffoldReach.Mesh : nullptr;
}
}
