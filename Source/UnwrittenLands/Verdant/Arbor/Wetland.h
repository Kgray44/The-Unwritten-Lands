#pragma once
#include <cstdint>

namespace Verdant::Arbor::Wetland
{
// SM_Wetland_<Name> in Arbor. Tangent SI dimensions multiply by a uniform
// positive scale. Grade is rise/run. Absolute relief from the fitted plane
// must pass over RootM. Full swept radius and height are in that local
// frame. TiltedRadiusM bounds island XY over the whole permitted grade.
// No sink, body, tide assumption, placement or water query. Use only at
// verified freshwater margins. The ecology owner supplies suitability.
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
    {431,"SoftRush","juncus_effusus","fruiting",1,.45,.14,.65,.22,.018,.07,.91,{4000,1456,528,372}},
    {432,"Reedmace","typha_latifolia","fruiting",1,.59,.18,.81,.16,.018,.08,1.35,{1906,694,316,208}},
    {433,"SallowSedge","carex_lurida","fruiting",2,.44,.19,.63,.27,.018,.07,.70,{3550,1744,640,270}},
    {434,"Bluejoint","calamagrostis_canadensis","flowering",2,.48,.19,.80,.26,.018,.08,1.27,{4482,1920,402,174}}
};

constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& F:Forms) if (F.Code==Code) return &F;
    return nullptr;
}
}
