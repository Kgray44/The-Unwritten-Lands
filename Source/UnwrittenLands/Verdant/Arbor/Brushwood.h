#pragma once
#include "Pocket.h"

namespace Verdant::Arbor::Brushwood
{
// A43 after an intact 113, 314, 114 or 315 display grant only.
// SM_Brushwood_<Name>. Same stem, soil contact, screens, material,
// posture, full wind and closed hard and soft bands. No new bodies,
// local tick, rights, ranking, terrain queries or per-instance fields.
using Compact::Profile;
using Compact::EdgesM;
using Compact::Screens;

constexpr Profile WithGrowth(Profile p,std::uint32_t a,std::uint32_t b,std::uint32_t c,std::uint32_t d)
{
    p.Triangles[0]=a;
    p.Triangles[1]=b;
    p.Triangles[2]=c;
    p.Triangles[3]=d;
    return p;
}

inline constexpr Profile Forms[]={
    WithGrowth(*Compact::Find(113),20684,5237,941,601),
    WithGrowth(*Compact::Find(314),9348,4001,1791,827),
    WithGrowth(*Pocket::Find(114),15374,3149,1055,721),
    WithGrowth(*Pocket::Find(315),10378,3842,1560,790)
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& P:Forms) if (P.Code==Code) return &P;
    return nullptr;
}
}
