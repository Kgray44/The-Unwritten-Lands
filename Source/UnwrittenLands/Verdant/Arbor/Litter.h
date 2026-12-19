#pragma once
#include <cstdint>

namespace Verdant::Arbor::Litter
{
// SI in a local tangent frame. Multiply RadiusM, ReliefM, DepthM and HeightM
// by uniform scale. Grade is rise/run of the fitted plane. ReliefM is the
// maximum absolute residual from that plane across the whole footprint.
// Local origin lies on the plane. Contact sinks are part of each mesh.
// Static, nonblocking, zero wind padding. No random or world dependencies.
struct Profile
{
    std::uint32_t Code;
    const char *Name, *Species, *Stage;
    double RadiusM, MaxGrade, ReliefM, DepthM, HeightM;
    double MinScale=.84, MaxScale=1.12;
};

// SM_Litter_<Name> under /Game/UnwrittenLands/Verdant/Arbor.
// Preserve UV0 for M_HerbWind, StemClass=0, common Wetness.
inline constexpr Profile Forms[] = {
    {401,"MapleCurl","acer_saccharum","senescent",.088,.52,.0015,.004,.036},
    {402,"MapleLace","acer_saccharum","skeletonized",.082,.52,.0015,.004,.028},
    {403,"BirchGold","betula_papyrifera","senescent",.062,.52,.0015,.004,.029},
    {404,"BirchTorn","betula_papyrifera","decayed",.054,.52,.0015,.004,.022},
    {405,"NeedleCast","picea_rubens","dry",.112,.44,.0015,.004,.015},
    {406,"ShedSpray","picea_rubens","browned",.125,.44,.003,.006,.044},
    {407,"ForkedTwig","acer_saccharum","dry",.173,.44,.003,.008,.049},
    {408,"StormStick","picea_rubens","fractured",.257,.44,.005,.012,.070},
    {409,"BarkScroll","betula_papyrifera","peeling",.083,.50,.002,.006,.041},
    {410,"Punkwood","acer_saccharum","rotten",.145,.40,.006,.015,.071}
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& F:Forms) if (F.Code==Code) return &F;
    return nullptr;
}
}
