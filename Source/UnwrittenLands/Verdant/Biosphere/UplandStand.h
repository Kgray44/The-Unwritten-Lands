#pragma once
#include "UplandTicket.h"
#include "ConnectedPlan.h"
#include "PilotProof.h"

namespace Verdant::Biosphere::Regional
{
// Additional receipt checks for the one editor trial. Never derive a
// placement or grant from these constants. The caller must still match
// world, stock, live support and every registered proxy at submission.
struct UplandReceipt
{
    int Trees,Physical,Herbs,Groups;
    PilotProof Proof;
};
inline std::optional<UplandReceipt> InspectUpland(const RegionalBatch& batch)
{
    if (!Upland205(batch.Input) || batch.Patch!=UplandPatch || batch.Used!=5 ||
        batch.Trees().size()!=17 || batch.Plants().size()!=271 || batch.Physical!=12) return {};
    constexpr PilotGroup groups[]={{101,0,1},{201,1,2},{202,3,7},{301,10,3},{302,13,4}};
    for (int k=0;k<batch.Used;++k)
    {
        const auto& g=batch.Families[k];
        if (g.Form!=groups[k].Form || g.First!=groups[k].First || g.Count!=groups[k].Count) return {};
        const auto* profile=LibraryTree::Find(g.Form);
        if (!profile) return {};
        for (const auto& p:batch.Trees().subspan(g.First,g.Count))
        {
            if (!UplandPoint(p.X,p.Y) || p.Form!=g.Form || p.Id!=TrunkId(p.I,p.J) ||
                p.Class!=profile->Class || p.Intent!=profile->Intent || !Approach(p)) return {};
        }
    }
    std::array<std::array<int,SpeciesCount>,RegionalBatch::Tiles> counts{};
    for (const auto& h:batch.Plants())
    {
        if (!UplandPoint(h.X,h.Y) || int(h.Kind)<0 || int(h.Kind)>=SpeciesCount) return {};
        const int i=int(std::floor(h.X/TileM))+AcrossPatch;
        const int j=int(std::floor(h.Y/TileM))+AcrossPatch;
        if (i<0 || i>=AcrossPatch || j<0 || j>=AcrossPatch) return {};
        ++counts[j*AcrossPatch+i][int(h.Kind)];
    }
    for (int i=0;i<RegionalBatch::Tiles;++i)
    {
        const auto& mix=batch.HabitatMix[i];
        if (mix.Revision!=1 || !batch.Centers[i].Ground.Valid()) return {};
        for (int k=0;k<SpeciesCount;++k) if (mix.Counts[k]!=counts[i][k]) return {};
    }
    const PilotProof proof(batch);
    if (proof.Ids!=0x1535f2d595dafd62ull || proof.Trunks!=0x431bdd1a25fec928ull ||
        proof.Full!=0xeb94c5a86e079305ull) return {};
    return UplandReceipt{int(batch.Trees().size()),batch.Physical,int(batch.Plants().size()),batch.Used,proof};
}
inline bool UplandBatch(const RegionalBatch& batch)
{
    return InspectUpland(batch).has_value();
}
}
