#pragma once
#include "Compact.h"

namespace Verdant::Arbor::Pocket
{
// Original white pine for brighter gaps, American beech for protected
// woodland. Explicit new grants only. Do not substitute 113 or 314 or
// classify beech as birch. Compact ground and wind constraints apply.
// SM_Pocket_<Name>, M_HerbWind class 1, 35/35/9 cm local padding.
using Compact::Profile;
using Compact::EdgesM;
using Compact::Screens;
inline constexpr Profile Forms[]={
    {114,"FiveNeedle","pinus_strobus",{7544,1989,741,465},
     {.07,.07,.12,.43,.44,.50,.53,.53,.50,.49},"releasing"},
    {315,"CopperBud","fagus_grandifolia",{7018,2402,1056,414},
     {.07,.07,.16,.45,.45,.47,.56,.56,.56,.56}}
};
constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& Form:Forms) if (Form.Code==Code) return &Form;
    return nullptr;
}
}
