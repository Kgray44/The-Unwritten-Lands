#pragma once
#include "../../CoastField.h"
#include "StandMeshes.h"

namespace Verdant::Arbor::Stand
{
// Optional display after admission of 101. Preserve the original physical
// key, proxy, parent snapshot and ID digest. Subdivide the *display* only.
// Slot 0 (null) keeps the existing 101. Share the Spire material and motion.
struct SpireCrown
{
    std::uint32_t Slot;
    const char *Mesh;
    std::uint32_t Triangles[4];
};
inline constexpr SpireCrown SpireCrowns[] = {
    {1,"SM_SpireCrown_Drawn",{18096,5505,2037,388}},
    {2,"SM_SpireCrown_Relay",{23170,6378,2400,464}}
};

// Supply the site exposure and Ramp(-.7,.7,Age) already used by Grow.
// Missing or invalid inputs retain the original Spire. These two factors
// describe variation within young adults and never change the growth stage.
inline const SpireCrown* SpireFor(std::uint32_t Code,std::uint64_t ParentId,double Exposure,double Maturity)
{
    if (Code!=101 || !ParentId || !(Exposure>=0. && Exposure<=1. && Maturity>=0. && Maturity<=1.))
        return nullptr;
    const auto Key=Coast::Scramble(std::uint32_t(ParentId)^Coast::Scramble(std::uint32_t(ParentId>>32))^0x36ef8775u);
    // Independent stable bud traits. Repeated exposure favours a forked
    // leader, sheltered growth a receding skirt. Both accumulate with age.
    // Integer thresholds after rounding the shared fields to 8-bit steps.
    const auto E=std::uint32_t(Coast::Ramp(.15,.47,Exposure)*256.+.5);
    const auto A=std::uint32_t(Maturity*256.+.5);
    const auto LeaderLoad=12u*256u+33u*E+16u*A;
    const auto Recession=20u*256u+20u*(256u-E)+36u*A;
    if ((Key&65535u)*100u >= (25600u-LeaderLoad)*256u) return &SpireCrowns[1];
    if ((Key>>16)*100u < Recession*256u) return &SpireCrowns[0];
    return nullptr;
}
}
