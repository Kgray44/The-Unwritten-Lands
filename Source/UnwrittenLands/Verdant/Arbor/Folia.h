#pragma once
#include "Broadleaf.h"

namespace Verdant::Arbor::Stand
{
// Optional mesh-only study. Reuse the accepted A4 subgroup, its original
// material, threshold schedule and physical profile. Vault here is Cove Vault.
inline constexpr CrownMesh Folia[] = {
    {202,0,"Vault",    {26111,7561,2627,518}},
    {203,0,"Reach",    {25539,6525,2277,464}},
    {302,0,"Lantern",  {16323,5128,2250,501}},
    {202,1,"Bower",    {25677,7561,2627,518}},
    {202,2,"HighFork", {20439,6329,2211,486}},
    {203,1,"Fan",      {19781,6217,2173,456}},
    {302,1,"Pillar",   {11531,4442,1886,421}},
    {302,2,"Arch",     {16903,4957,2202,485}}
};
constexpr const CrownMesh* FoliaFor(std::uint32_t Code,std::uint32_t Slot)
{
    for (const auto& M : Folia)
        if (M.Code==Code && M.Slot==Slot) return &M;
    return nullptr;
}
}
