#pragma once
#include "Midstory.h"

namespace Verdant::Arbor::Midstory
{
// A35. Substitute display only after A32 grant. Same 0.5 m swept
// bands, exact previous axes, bark and nodal weights. Use SM_Layered_
// with the original Name, and a separate MID per form.
constexpr Profile Shade(std::uint32_t Code,std::uint32_t Near,std::uint32_t Middle,
                        std::uint32_t Low,std::uint32_t Far)
{
    auto Description=*Find(Code);
    Description.Triangles[0]=Near;
    Description.Triangles[1]=Middle;
    Description.Triangles[2]=Low;
    Description.Triangles[3]=Far;
    return Description;
}
inline constexpr Profile Layered[]={
    Shade(111,10152,3562,950,414),
    Shade(112,7172,2644,706,338),
    Shade(311,8188,1847,484,222)
};
}
