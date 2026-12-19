#pragma once
#include <cstdint>

namespace Verdant::Arbor::Juvenile
{
// Small flexible understorey plants. SM_Juvenile_<Name>. No rigid trunk
// proxy, collision or world identity change. Use the shared class-1 MID.
// Tangent pose, no extra sink, SI lengths multiplied by uniform scale.
// MaxGrade in rise/run. Check plane deviation <= scaled ReliefM throughout
// scaled RootM. Use scaled TiltedRadiusM for spacing on sloping ground.
struct Profile
{
    std::uint32_t Code;
    const char *Name,*Species,*Stage;
    int StemClass;
    double RadiusM,RootM,TiltedRadiusM,MaxGrade,ReliefM,DepthM,HeightM;
    std::uint32_t Triangles[4];
    double MinScale=.84,MaxScale=1.12;
};
inline constexpr Profile Forms[] = {
    {441,"CandleFir","abies_balsamea","juvenile",1,
     .35,.045,.62,.48,.012,.064,.85,{7923,2182,1370,615}},
    {442,"ShadeFir","abies_balsamea","suppressed",1,
     .41,.061,.59,.48,.012,.064,.57,{5929,1620,996,451}},
    {443,"BowHemlock","tsuga_canadensis","juvenile",1,
     .39,.054,.64,.48,.012,.064,.86,{6869,1868,1092,509}},
    {444,"LayerHemlock","tsuga_canadensis","suppressed",1,
     .42,.065,.61,.48,.012,.064,.61,{5510,1495,850,407}}
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& F:Forms) if (F.Code==Code) return &F;
    return nullptr;
}
}
