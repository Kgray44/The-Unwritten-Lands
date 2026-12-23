#pragma once
#include "SawStock.h"
#include "../Quartermaster/PackTransformation.h"
namespace Artisan
{
struct SawTransaction{
    SawRequest Shape{};
    Quartermaster::ClaimOrder Consume{};
    std::uint64_t Bench=0,GraphRevision=0;
    std::array<Quartermaster::PackNode,2> Outputs{};
};
struct SawAccess{bool Authorized=false,ToolReady=false,OutputReady=false,LocalSupported=false,FreshIds=false;};
struct SawTransactionPlan{
    Quartermaster::CutStatus Status=Quartermaster::CutStatus::Invalid;
    Quartermaster::MaterialClaims Claims{};
    Quartermaster::PackGraph Graph{};
    SawProposal Material{};
    Quartermaster::PackTransform Transform{};
};
// Atomic proposal joining the actual measured stock, whole-piece staged claim,
// current physical support, and exact output custody. Core commits both
// revisions or neither, with a durable command receipt at its single owner.
inline SawTransactionPlan PlanSawTransaction(const Quartermaster::MaterialClaims& C,const Quartermaster::PackGraph& G,
    const TimberStock& B,const SawTransaction& R,std::span<const Quartermaster::StockPiece> Stock,
    std::span<const std::uint64_t> Live,SawAccess A)
{
    using namespace Quartermaster;
    const auto Refuse=[&](CutStatus S){SawTransactionPlan P;P.Status=S;P.Claims=C;P.Graph=G;return P;};
    if(!A.Authorized||!A.ToolReady||!A.OutputReady||!A.LocalSupported||!A.FreshIds)return Refuse(CutStatus::Denied);
    if(!ValidClaims(C)||C.World!=G.World||G.World!=B.World||R.Consume.World!=B.World||
       R.Consume.Step!=ClaimStep::Consume||Live.size()>256||Stock.size()>256)return Refuse(CutStatus::Invalid);
    for(std::size_t I=0;I<Live.size();++I)
        if(!Live[I]||std::find(Live.begin(),Live.begin()+I,Live[I])!=Live.begin()+I)return Refuse(CutStatus::Invalid);
    const auto Has=[&](auto Id){return std::find(Live.begin(),Live.end(),Id)!=Live.end();};
    if(!Has(B.Id)||Has(R.Shape.BlankId)||Has(R.Shape.RemnantId))return Refuse(CutStatus::Unavailable);
    const auto* Claim=CutClaim(C,{R.Consume,B.Id,B.LengthMm});
    if(!Claim||Claim->Status!=ClaimStatus::Staged)return Refuse(CutStatus::Unavailable);
    bool Found=false;
    for(const auto& S:Stock)if(S.Id==B.Id){
        if(Found||S.LengthMm!=B.LengthMm)return Refuse(CutStatus::Conflict);
        Found=true;
    }
    if(!Found)return Refuse(CutStatus::Unavailable);
    const auto Material=PlanSawStock(B,R.Shape,true,true);
    if(!Material.Valid)return Refuse(CutStatus::Invalid);
    const auto N=FindPack(G,B.Id);
    if(N==MaxPackNodes||G.Nodes[N].Shell.MassGrams!=B.DryGrams+B.WaterGrams||
       G.Nodes[N].Shell.VolumeCm3!=(B.TotalMm3+999)/1000)return Refuse(CutStatus::Conflict);
    if(R.Outputs[0].Id!=R.Shape.BlankId||R.Outputs[1].Id!=R.Shape.RemnantId||
       R.Outputs[0].Shell.MassGrams!=Material.Blank.DryGrams+WaterGrams(Material.Blank)||
       R.Outputs[1].Shell.MassGrams!=Material.RemnantDry+Material.RemnantWater)return Refuse(CutStatus::Invalid);
    const auto& E=R.Outputs[0].Shell.EnvelopeMm;
    if(E!=Extents{R.Shape.LengthMm,R.Shape.WidthMm,R.Shape.DepthMm}||
       R.Outputs[0].Shell.VolumeCm3!=(std::int64_t(R.Shape.LengthMm)*R.Shape.WidthMm*R.Shape.DepthMm+999)/1000)
        return Refuse(CutStatus::Invalid);
    PackTransform T{G.World,R.GraphRevision,B.Id,R.Bench,Material.KerfDry+Material.KerfWater,2};
    T.Outputs[0]=R.Outputs[0];T.Outputs[1]=R.Outputs[1];
    const auto Pack=PlanPackTransform(G,T,{true,true,true,true});
    if(Pack.Status!=PackResult::Ready)return Refuse(CutStatus::Unavailable);
    auto Next=C;
    if(UpdateClaims(Next,R.Consume,Stock,true)!=ClaimResult::Applied)return Refuse(CutStatus::Unavailable);
    return {CutStatus::Ready,Next,Pack.Graph,Material,T};
}
}
