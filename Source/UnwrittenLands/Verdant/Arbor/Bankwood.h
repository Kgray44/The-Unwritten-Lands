#pragma once
#include "Hillside.h"

namespace Verdant::Arbor::Hillside
{
// A30. Only for signed slope rows. A missing asset invalidates the
// mixed display. Do not fall through to the shallow original art.
struct BankMesh
{
    Stand::Profile Limits;
    const char *Mesh, *Material;
    std::uint32_t Triangles[4];
};

constexpr Stand::Profile BankProfile(std::uint32_t Code)
{
    auto F=*Stand::Find(Code);
    F.MaxGrade=.52;
    F.ReliefM=F.RootM==1.15 ? .598 : .52;
    return F;
}

inline constexpr BankMesh Bankwood[] = {
    {BankProfile(102),"SM_Bankwood_Gale","MI_RedSpruceC_Gale",{21826,6040,2132,392}},
    {BankProfile(202),"SM_Bankwood_Vault","MI_SugarMaple_Vault",{26531,7561,2627,518}},
    {BankProfile(203),"SM_Bankwood_Reach","MI_SugarMaple_Reach",{25959,6525,2277,464}},
    {BankProfile(302),"SM_Bankwood_Lantern","MI_PaperBirch_Lantern",{16659,5128,2250,501}}
};

constexpr const BankMesh* BankFor(std::uint32_t Code)
{
    for (const auto& B:Bankwood)
        if (B.Limits.Code==Code) return &B;
    return nullptr;
}
}
