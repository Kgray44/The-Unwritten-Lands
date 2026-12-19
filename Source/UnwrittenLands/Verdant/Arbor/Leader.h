#pragma once
#include "StandMeshes.h"

namespace Verdant::Arbor::Stand
{
// Optional art only. Preserve parent stage, proxy, material instance, bounds,
// screen sizes and yaw. Reuse the Cove needle mask with the parent uniforms.
struct LeaderMesh
{
    std::uint32_t Code;
    const char* Mesh;
    std::uint32_t Triangles[4];
};
inline constexpr LeaderMesh Leaders[] = {
    {101,"SM_RedSpruceLeader_Spire",{22237,6217,2287,436}},
    {102,"SM_RedSpruceLeader_Gale", {21616,5983,2162,392}},
    {103,"SM_RedSpruceLeader_Break",{16906,5298,1892,284}}
};
constexpr const LeaderMesh* LeaderFor(std::uint32_t Code)
{
    for (const auto& M:Leaders)
        if (M.Code==Code) return &M;
    return nullptr;
}
}
