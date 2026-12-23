#pragma once
#include "SettlementLedger.h"
#include "PackTransformation.h"
namespace Quartermaster
{
struct StackSplitOrder
{
    std::uint64_t World=0,GraphRevision=0,StockRevision=0,Source=0,Material=0;
    StockUnit Unit=StockUnit::Count;
    std::int64_t Amount=0;
    PackNode Portion{},Remainder{};
};
struct StackSplitPlan{
    PackResult Status=PackResult::Invalid;
    PackGraph Graph{};
    StockView Portion{},Remainder{};
};
// Homogeneous bulk stock only. Measured physical envelopes are supplied by
// Core; no unit mixing, remote withdrawal, reservation split or length-stock
// surrogate. Both new IDs and exact quantity records commit together.
inline StackSplitPlan SplitStack(const PackGraph& G,const StockView& S,const StackSplitOrder& R,
    bool Authorized,bool FreshIds)
{
    const auto Refuse=[&](PackResult P){StackSplitPlan X;X.Status=P;X.Graph=G;return X;};
    if(!Authorized||!FreshIds||!S.Visible||!S.LocalReachable||S.Protected||S.State!=StockState::Free)
        return Refuse(PackResult::Denied);
    if(R.World!=G.World||S.World!=R.World||S.Revision!=R.StockRevision||R.GraphRevision!=G.Revision)
        return Refuse(PackResult::Stale);
    if(!S.Revision||S.Revision==UINT64_MAX||!S.Material||S.Material!=R.Material||S.Id!=R.Source||S.Unit!=R.Unit||
       (R.Unit!=StockUnit::Count&&R.Unit!=StockUnit::Gram&&R.Unit!=StockUnit::Millilitre)||
       S.Quantity<=1||S.Quantity>1000000000LL||R.Amount<=0||R.Amount>=S.Quantity)return Refuse(PackResult::Invalid);
    const auto I=FindPack(G,S.Id);
    if(I==MaxPackNodes||G.Nodes[I].Parent!=S.Store||G.Nodes[I].Shell.MassGrams<=0||
       G.Nodes[I].Shell.MassGrams>1000000000LL)return Refuse(PackResult::Invalid);
    const auto Mass=G.Nodes[I].Shell.MassGrams;
    if(R.Unit==StockUnit::Gram&&S.Quantity!=Mass)return Refuse(PackResult::Invalid);
    const auto Part=Mass*R.Amount/S.Quantity;
    if(!Part||Part>=Mass||R.Portion.Shell.MassGrams!=Part||R.Remainder.Shell.MassGrams!=Mass-Part)
        return Refuse(PackResult::Invalid);
    PackTransform T{G.World,G.Revision,S.Id,S.Store,0,2};
    T.Outputs[0]=R.Portion;T.Outputs[1]=R.Remainder;
    const auto Pack=PlanPackTransform(G,T,{true,true,true,true});
    if(Pack.Status!=PackResult::Ready)return Refuse(Pack.Status);
    auto A=S,B=S;A.Id=R.Portion.Id;B.Id=R.Remainder.Id;A.Quantity=R.Amount;B.Quantity=S.Quantity-R.Amount;
    ++A.Revision;++B.Revision;
    return {PackResult::Ready,Pack.Graph,A,B};
}
}
