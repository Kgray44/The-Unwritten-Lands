#pragma once
#include "PackGraph.h"
namespace Quartermaster
{
// Only for the local authoritative transformation of an indivisible rigid
// material item. Material-specific geometry, composition and rights must
// have already been verified by their actual owner. This is the custody
// counterpart, not a generic inventory item grant.
struct PackTransform{
    std::uint64_t World=0,Revision=0,Source=0,Support=0;
    std::int64_t WasteGrams=0;
    std::size_t Count=0;
    std::array<PackNode,8> Outputs{};
};
struct TransformAccess{bool Authorized=false,LocalSupport=false,MaterialReceipt=false,FreshWorldIds=false;};
inline PackPlan PlanPackTransform(const PackGraph& G,const PackTransform& T,TransformAccess Access)
{
    const auto Refuse=[&](PackResult R){return PackPlan{R,G};};
    if(T.World!=G.World||T.Revision!=G.Revision)return Refuse(PackResult::Stale);
    if(!Access.Authorized||!Access.LocalSupport||!Access.MaterialReceipt||!Access.FreshWorldIds)
        return Refuse(PackResult::Denied);
    const auto Valid=ValidateGraph(G);if(Valid!=PackResult::Ready)return Refuse(Valid);
    const auto I=FindPack(G,T.Source);
    if(I==MaxPackNodes||!T.Support||G.Nodes[I].Parent!=T.Support||G.Nodes[I].Container||
       !T.Count||T.Count>T.Outputs.size()||T.WasteGrams<0||G.Count-1+T.Count>MaxPackNodes||
       G.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(PackResult::Invalid);
    if(G.Nodes[I].Pinned)return Refuse(PackResult::Pinned);
    if(SealedAncestor(G,T.Support))return Refuse(PackResult::Sealed);
    auto Mass=T.WasteGrams;
    for(std::size_t J=0;J<T.Count;++J){
        const auto& N=T.Outputs[J];
        if(!N.Id||FindPack(G,N.Id)!=MaxPackNodes||N.Parent!=T.Support||N.Container||N.Pinned||N.Sealed||
           !AddBounded(Mass,N.Shell.MassGrams))return Refuse(PackResult::Invalid);
        for(std::size_t K=0;K<J;++K)if(T.Outputs[K].Id==N.Id)return Refuse(PackResult::Invalid);
    }
    for(std::size_t J=T.Count;J<T.Outputs.size();++J)if(T.Outputs[J]!=PackNode{})return Refuse(PackResult::Invalid);
    if(Mass!=G.Nodes[I].Shell.MassGrams)return Refuse(PackResult::Invalid);
    auto Next=G;
    for(std::size_t J=I+1;J<Next.Count;++J)Next.Nodes[J-1]=Next.Nodes[J];
    Next.Nodes[--Next.Count]={};
    for(std::size_t J=0;J<T.Count;++J)Next.Nodes[Next.Count++]=T.Outputs[J];
    const auto Result=ValidateGraph(Next);
    if(Result!=PackResult::Ready)return Refuse(Result);
    ++Next.Revision;return {PackResult::Ready,Next};
}
}
