#pragma once
#include <array>
#include <cstdint>

namespace Verdant::Arbor::Compact
{
// Isolated shade cohort. Never infer a birch from the hundreds digit.
// New grants only. Upright yaw in the island frame, uniform scale, root
// pivot at actual dry ground, no added sink or collision. SI lengths scale
// together. Preserve exclusions and screen the full disk for limb clearance.
// SM_Compact_<Name> uses M_HerbWind class 1. Local padding 35/35/9 cm.
inline constexpr double Screens[4]={1.,.23,.095,.037};
inline constexpr std::array<double,11> EdgesM={-.23,0.,.25,.50,.75,1.,1.25,1.5,1.75,2.,2.15};

struct Profile
{
    std::uint32_t Code;
    const char *Name,*Species;
    std::uint32_t Triangles[4];
    // Closed intervals over EdgesM including wood, all tiers and wind.
    std::array<double,10> BandRadiusM;
    const char *Stage="suppressed";
    int StemClass=1;
    double RadiusM=.60,RootM=.34,MaxGrade=.52,ReliefM=.1768;
    double MinScale=.90,MaxScale=1.06,BranchM=.46,HeightM=2.15;
    double StemRadiusM=.028,DepthM=.23;
    bool Decorative=true;
};

inline constexpr Profile Forms[]={
    {113,"SpindleFir","abies_balsamea",{14384,3837,567,297},
     {.07,.07,.14,.47,.48,.52,.55,.55,.55,.52}},
    {314,"Goldstem","betula_alleghaniensis",{7104,2813,1371,495},
     {.07,.07,.16,.42,.47,.50,.53,.57,.57,.52}}
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& Form:Forms) if (Form.Code==Code) return &Form;
    return nullptr;
}
}
