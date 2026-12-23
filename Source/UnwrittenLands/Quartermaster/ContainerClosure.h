#pragma once
#include "PackGraph.h"
namespace Quartermaster
{
// Core supplies the physical closure capability and the current access,
// support and interaction facts. A preview never changes custody.
struct ClosureOrder
{
    std::uint64_t World=0,Revision=0,Container=0;
    bool Seal=false,Authorized=false,Reachable=false,Supported=false,ClosureCapable=false;
};
inline PackPlan PlanClosure(const PackGraph& G,const ClosureOrder& O)
{
    const auto Refuse=[&](PackResult R){return PackPlan{R,G};};
    if(O.World!=G.World||O.Revision!=G.Revision)return Refuse(PackResult::Stale);
    if(!O.Authorized||!O.Reachable||!O.Supported||!O.ClosureCapable)return Refuse(PackResult::Denied);
    const auto Valid=ValidateGraph(G);
    if(Valid!=PackResult::Ready)return Refuse(Valid);
    const auto I=FindPack(G,O.Container);
    if(I==MaxPackNodes||!G.Nodes[I].Container||!G.Nodes[I].Parent)return Refuse(PackResult::Invalid);
    if(SealedAncestor(G,G.Nodes[I].Parent))return Refuse(PackResult::Sealed);
    if(G.Nodes[I].Sealed==O.Seal)return Refuse(PackResult::Unchanged);
    if(G.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(PackResult::Invalid);
    auto Next=G;Next.Nodes[I].Sealed=O.Seal;++Next.Revision;
    return {PackResult::Ready,Next};
}
}
