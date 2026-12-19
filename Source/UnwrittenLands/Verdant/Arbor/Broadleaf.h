#pragma once

#include "../../CoastField.h"
#include "StandMeshes.h"

namespace Verdant::Arbor::Stand
{
// Display only, after validation of the unmodified parent descriptor and
// its physical grant. Group by (Code, Slot). Retain the parent's material,
// pose, crown/clearance bounds, wind profile, stage and interaction key.
struct CrownMesh
{
    std::uint32_t Code, Slot;
    const char* Name;
    std::uint32_t Triangles[4];
};
inline constexpr CrownMesh Broadleaf[] = {
    {202,1,"Bower",    {24880,7308,2594,518}},
    {202,2,"HighFork", {19642,6076,2178,486}},
    {203,1,"Fan",      {18984,5964,2140,456}},
    {302,1,"Pillar",   {10558,4141,1781,421}},
    {302,2,"Arch",     {15930,4656,2097,485}}
};

// Null keeps the original display mesh, including Cove Vault where enabled.
// No instance order, frame, quality setting, camera or generator RNG input.
inline const CrownMesh* CrownFor(std::uint32_t Code,std::uint64_t Id)
{
    if (!Id || (Code!=202 && Code!=203 && Code!=302)) return nullptr;
    const auto Tree=Coast::Scramble(std::uint32_t(Id^(Id>>32)));
    const auto Key=Coast::Scramble(Tree^Coast::Scramble(Code));
    const auto Slot=Key%(Code==203 ? 2u : 3u);
    for (const auto& M : Broadleaf)
        if (M.Code==Code && M.Slot==Slot) return &M;
    return nullptr;
}
}
