#pragma once
#include "Midstory.h"

namespace Verdant::Arbor::Riparian
{
// Private V13 candidates only. Require explicit mapping by species
// before any grant, including light, event and litter classification.
// The Switch skin provides a shader, not a birch habitat identity.
// Upright yaw, 0.90..1.06 uniform, no added sink. Check the final dry
// bank under full support, excluding scour, salt and navigation lanes.
// Require MaxGrade on every touched triangle over RadiusM * Scale
// beyond the root too, or independently clear the entire swept set
// against final terrain, preserving at least .02 m * Scale of clearance.
using Profile=Midstory::Profile;
inline constexpr Profile Forms[]={
    {312,"Speckled","alnus_incana_rugosa","young","MI_PaperBirch_Switch",
     1.21,.97,1.16,3.18,.81,2.98,{11582,2088,1009,503}},
    {313,"Sallow","salix","young","MI_PaperBirch_Switch",
     1.20,.91,.91,3.80,.98,3.62,{10880,2808,1249,503}}
};
constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& P:Forms)
        if (P.Code==Code) return &P;
    return nullptr;
}
// One MID per form. HeightCm=100*LeaderM, ShaftLockCm=24,
// Compliance as above. Use Midstory::Screens and the shared weather.
}
