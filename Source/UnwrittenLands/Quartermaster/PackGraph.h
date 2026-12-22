#pragma once

#include "TravelFit.h"
#include <limits>

namespace Quartermaster
{
// Bounded projection of the authority's existing custody records. This is a
// proposal/validation seam, not a second inventory, save or identity issuer.
constexpr std::size_t MaxPackNodes=64, MaxPackDepth=8;
struct PackNode
{
    std::uint64_t Id=0, Parent=0; // Parent zero only for host-provided support roots.
    PackedForm Shell{};
    PackLimits Limits{};
    bool Container=false, Pinned=false, Sealed=false;
    bool operator==(const PackNode&) const = default;
};
struct PackGraph
{
    std::uint64_t World=0, Revision=0;
    std::size_t Count=0;
    std::array<PackNode,MaxPackNodes> Nodes{};
    bool operator==(const PackGraph&) const = default;
};
enum class PackResult : std::uint8_t { Ready, Invalid, Cycle, Depth, Mass, Volume, Aperture, Bay, Denied, Pinned, Sealed, Stale, Unchanged };
inline std::size_t FindPack(const PackGraph& G,std::uint64_t Id)
{
    if (Id && G.Count<=MaxPackNodes)
        for (std::size_t I=0; I<G.Count; ++I)
            if (G.Nodes[I].Id==Id) return I;
    return MaxPackNodes;
}
inline bool AddBounded(std::int64_t& A,std::int64_t B)
{
    if (A<0 || B<0 || B>std::numeric_limits<std::int64_t>::max()-A) return false;
    A+=B; return true;
}
inline PackResult MapFit(Fit F)
{
    switch(F) {
    case Fit::Fits: return PackResult::Ready;
    case Fit::Mass: return PackResult::Mass;
    case Fit::Volume: return PackResult::Volume;
    case Fit::Aperture: return PackResult::Aperture;
    case Fit::Bay: return PackResult::Bay;
    default: return PackResult::Invalid;
    }
}
struct PackEvaluation
{
    PackResult Status=PackResult::Invalid;
    std::array<PackedLoad,MaxPackNodes> Loads{};
    std::array<std::int64_t,MaxPackNodes> Gross{};
};
inline PackEvaluation EvaluateGraph(const PackGraph& G)
{
    PackEvaluation E;
    if (!G.World || !G.Revision || !G.Count || G.Count>MaxPackNodes) return E;
    std::array<std::size_t,MaxPackNodes> Depth{};
    for (std::size_t I=0; I<G.Count; ++I) {
        const auto& N=G.Nodes[I];
        if (!N.Id || FindPack(G,N.Id)!=I || N.Shell.MassGrams<=0 ||
            N.Shell.VolumeCm3<=0 || !Positive(N.Shell.EnvelopeMm) ||
            (!N.Container && (N.Sealed || !N.Parent || N.Limits!=PackLimits{}))) return E;
        if (N.Container && (N.Limits.MassGrams<=0 || N.Limits.VolumeCm3<=0 ||
            !Positive(N.Limits.OpeningMm) || !Positive(N.Limits.BayMm))) return E;
        std::uint64_t Anc=N.Parent;
        std::size_t D=0;
        while (Anc) {
            const auto J=FindPack(G,Anc);
            if (J==MaxPackNodes || !G.Nodes[J].Container) return E;
            if (J==I || ++D>=G.Count) { E.Status=PackResult::Cycle; return E; }
            if (D>MaxPackDepth) { E.Status=PackResult::Depth; return E; }
            Anc=G.Nodes[J].Parent;
        }
        Depth[I]=D;
        E.Gross[I]=N.Shell.MassGrams;
    }
    for (std::size_t I=G.Count; I<MaxPackNodes; ++I)
        if (G.Nodes[I]!=PackNode{}) return E;
    // Bottom-up: child gross is counted once, only its shell occupies its parent's volume.
    for (std::size_t D=MaxPackDepth; D>0; --D)
        for (std::size_t I=0; I<G.Count; ++I) {
            if (Depth[I]!=D) continue;
            const auto J=FindPack(G,G.Nodes[I].Parent);
            auto Form=G.Nodes[I].Shell;
            Form.MassGrams=E.Gross[I];
            const auto F=MapFit(AssessFit(G.Nodes[J].Limits,E.Loads[J],Form));
            if (F!=PackResult::Ready) { E.Status=F; return E; }
            if (!AddBounded(E.Loads[J].MassGrams,Form.MassGrams) ||
                !AddBounded(E.Loads[J].VolumeCm3,Form.VolumeCm3) ||
                !AddBounded(E.Gross[J],Form.MassGrams)) return E;
        }
    E.Status=PackResult::Ready; return E;
}
inline PackResult ValidateGraph(const PackGraph& G) { return EvaluateGraph(G).Status; }
struct PackLoadQuery { bool Valid=false; PackedLoad Contents{}; };
inline PackLoadQuery LoadOf(const PackGraph& G,std::uint64_t Id)
{
    const auto E=EvaluateGraph(G);
    const auto I=FindPack(G,Id);
    return E.Status==PackResult::Ready && I!=MaxPackNodes ?
        PackLoadQuery{true,E.Loads[I]} : PackLoadQuery{};
}
struct PackMove
{
    std::uint64_t World=0, Revision=0, Item=0, Destination=0;
    // Host-resolved source authorization, receiver consent, reach/physical support.
    bool SourceAllowed=false, DestinationAllowed=false, ReachAndSupport=false;
};
struct PackPlan { PackResult Status=PackResult::Invalid; PackGraph Graph{}; };
inline bool SealedAncestor(const PackGraph& G,std::uint64_t Anc)
{
    // Only called after graph validation.
    while (Anc) {
        const auto I=FindPack(G,Anc);
        if (G.Nodes[I].Sealed) return true;
        Anc=G.Nodes[I].Parent;
    }
    return false;
}
inline PackPlan MovePack(const PackGraph& G,const PackMove& M)
{
    const auto Refuse=[&](PackResult R){return PackPlan{R,G};};
    if (M.World!=G.World || M.Revision!=G.Revision) return Refuse(PackResult::Stale);
    if (!M.SourceAllowed || !M.DestinationAllowed || !M.ReachAndSupport) return Refuse(PackResult::Denied);
    const auto Valid=ValidateGraph(G);
    if (Valid!=PackResult::Ready) return Refuse(Valid);
    const auto I=FindPack(G,M.Item), J=FindPack(G,M.Destination);
    if (I==MaxPackNodes || J==MaxPackNodes || !G.Nodes[I].Parent || !G.Nodes[J].Container)
        return Refuse(PackResult::Invalid);
    if (G.Nodes[I].Pinned) return Refuse(PackResult::Pinned);
    if (SealedAncestor(G,G.Nodes[I].Parent) || SealedAncestor(G,M.Destination))
        return Refuse(PackResult::Sealed);
    if (G.Nodes[I].Parent==M.Destination) return Refuse(PackResult::Unchanged);
    if (G.Revision==std::numeric_limits<std::uint64_t>::max()) return Refuse(PackResult::Invalid);
    auto Next=G;
    Next.Nodes[I].Parent=M.Destination;
    const auto R=ValidateGraph(Next);
    if (R!=PackResult::Ready) return Refuse(R);
    ++Next.Revision;
    return {PackResult::Ready,Next};
}
}
