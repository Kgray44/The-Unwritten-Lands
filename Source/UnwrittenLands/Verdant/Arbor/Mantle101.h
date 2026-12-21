#pragma once
#include "Canopy.h"
#include <string_view>

// A106. Alternate display only on all six frozen 101 groups together.
// Keep the approved parent population, exact matrices and physical indices.
// Never use this name as an A103 directional reservation.
namespace Verdant::Arbor::Stand
{
inline constexpr SpireCrown Mantle101[] = {
    {0,"SM_Mantle_Pennon",{24128,6685,2371,436}},
    {1,"SM_Mantle_Drape",{25566,7197,2527,452}},
    {2,"SM_Mantle_Saddle",{25176,7086,2544,464}}
};
static_assert([](){
    for(unsigned i=0;i<3;++i)
    {
        if(Mantle101[i].Slot!=i || Canopy101[i].Slot!=i) return false;
        for(unsigned l=0;l<4;++l)
            if(Mantle101[i].Triangles[l]!=Canopy101[i].Triangles[l]) return false;
    }
    return true;
}());

// Only after validating all displays. Exact canonical parent for shed seats.
constexpr const char* MantleParent(std::string_view actual)
{
    for(const auto& shape:Mantle101)
        if(actual==shape.Mesh) return Canopy101[shape.Slot].Mesh;
    return nullptr;
}
}
