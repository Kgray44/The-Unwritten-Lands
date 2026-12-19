#pragma once
#include "Juvenile.h"

namespace Verdant::Arbor::Underspray
{
// Optional SM_Underspray_<Name> art on an existing juvenile ticket only.
// Use Juvenile::Forms for every ecological rule, physical bound and code.
constexpr Juvenile::Profile Variant(std::uint32_t Code, std::uint32_t Near,
    std::uint32_t Middle, std::uint32_t Distant, std::uint32_t Far)
{
    auto P=*Juvenile::Find(Code);
    P.Triangles[0]=Near;
    P.Triangles[1]=Middle;
    P.Triangles[2]=Distant;
    P.Triangles[3]=Far;
    return P;
}

inline constexpr Juvenile::Profile Forms[] = {
    Variant(441,10513,2392,1112,574),
    Variant(442,7699,1759,810,420),
    Variant(443,9697,2430,1034,566),
    Variant(444,8040,2029,840,458)
};

constexpr const Juvenile::Profile* Find(std::uint32_t Code)
{
    for (const auto& F:Forms) if (F.Code==Code) return &F;
    return nullptr;
}
}
