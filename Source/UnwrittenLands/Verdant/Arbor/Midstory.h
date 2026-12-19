#pragma once
#include <cstdint>

namespace Verdant::Arbor::Midstory
{
// Local SI with upright yaw and uniform scale. Multiply all lengths
// by Scale. No additional sink, rigid body or physical grant. Check
// support on every triangle in RootM. Outside that disk require branch
// separation, or extend the grade check over the swept crown.
struct Profile
{
    std::uint32_t Code;
    const char *Name,*Species,*Stage,*Material;
    double RadiusM,BranchM,FirstLeafM,HeightM,Compliance,LeaderM;
    std::uint32_t Triangles[4];
    double RootM=.65,MaxGrade=.52,ReliefM=.338,MinScale=.90,MaxScale=1.06;
    double StemRadiusM=.028,DepthM=.14;
    bool Decorative=true;
};

inline constexpr Profile Forms[] = {
    {111,"Steeple","abies_balsamea","releasing","MI_RedSpruceC_Spire",
     1.19,.64,.64,4.23,.96,4.03,{7944,2688,858,322}},
    {112,"Curtain","tsuga_canadensis","suppressed","MI_RedSpruceC_Spire",
     1.25,.53,.53,3.54,.86,3.28,{4868,1732,610,274}},
    {311,"Gilded","betula_alleghaniensis","releasing","MI_PaperBirch_Switch",
     1.23,.87,1.57,4.60,.92,4.40,{6676,1448,442,194}}
};
constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& P:Forms)
        if (Code==P.Code) return &P;
    return nullptr;
}
// SM_Midstory_<Name>. Use the existing per-species MID from Material
// with HeightCm=100*LeaderM, Compliance and the ordinary weather inputs.
// Conifers use the existing Cove needle coverage override. Keep the
// juvenile birch shaft lock at 24 cm. All share the original wind clamp.
inline constexpr double Screens[4]={1.,.31,.133,.052};
}
