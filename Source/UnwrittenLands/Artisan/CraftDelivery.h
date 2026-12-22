#pragma once
#include "SawTransaction.h"
#include "DugoutRecord.h"
namespace Artisan
{
template<class Artifact>
struct CraftDeliveryPlan
{
    Quartermaster::CutStatus Status=Quartermaster::CutStatus::Invalid;
    Quartermaster::MaterialClaims Claims{};
    Quartermaster::PackGraph Graph{};
    Artifact Craft{};
    Quartermaster::PackTransform Transform{};
};
struct BenchCustody
{
    std::uint64_t Support=0,GraphRevision=0;
    bool LocalSupported=false,FreshIds=false;
};
namespace Detail{
inline bool BilletOnBench(const Quartermaster::PackGraph& G,const Billet& B)
{
    using namespace Quartermaster;
    const auto I=FindPack(G,B.Id);
    return G.World==B.World&&I!=MaxPackNodes&&G.Nodes[I].Shell==PackedForm{
        B.DryGrams+WaterGrams(B),(Volume(B)+999)/1000,{B.LengthMm,B.WidthMm,B.DepthMm}};
}
inline Quartermaster::PackNode Physical(std::uint64_t Id,std::uint64_t Bench,std::int64_t Mass,
    std::int64_t VolumeMm3,Quartermaster::Extents E)
{return {Id,Bench,{Mass,(VolumeMm3+999)/1000,E}};}
}
inline CraftDeliveryPlan<PaddlePlan> DeliverPaddle(const MaterialClaims& C,const Quartermaster::PackGraph& G,
    const Billet& B,const PaddleOrder& R,std::span<const Quartermaster::StockPiece> Stock,
    std::span<const std::uint64_t> Live,PaddleAccess A,BenchCustody Bench)
{
    using namespace Quartermaster;
    const auto Refuse=[&](CutStatus S){CraftDeliveryPlan<PaddlePlan> P;P.Status=S;P.Claims=C;P.Graph=G;return P;};
    if(!Bench.LocalSupported||!Bench.FreshIds)return Refuse(CutStatus::Denied);
    auto P=PlanPaddle(C,B,R,Stock,Live,A);
    if(P.Status!=CutStatus::Ready)return Refuse(P.Status);
    if(!Detail::BilletOnBench(G,B))return Refuse(CutStatus::Conflict);
    // The derived geometry produces the packed shape, not a caller estimate.
    std::int64_t V=0;std::int32_t W=0,D=0;
    for(std::size_t I=0;I<R.Shape.Count;++I){const auto S=R.Shape.Parts[I];V+=std::int64_t(S.LengthMm)*S.WidthMm*S.DepthMm;W=std::max(W,S.WidthMm);D=std::max(D,S.DepthMm);}
    const auto& M=P.Geometry;
    PackTransform T{G.World,Bench.GraphRevision,B.Id,Bench.Support,M.DryWaste+M.WaterWaste,R.OffcutId?2u:1u};
    T.Outputs[0]=Detail::Physical(R.PaddleId,Bench.Support,M.DryOutput+M.WaterOutput,V,{B.LengthMm,W,D});
    if(R.OffcutId)T.Outputs[1]=Detail::Physical(R.OffcutId,Bench.Support,M.DryOffcut+M.WaterOffcut,
        std::int64_t(B.LengthMm)*M.OffcutWidthMm*B.DepthMm,{B.LengthMm,M.OffcutWidthMm,B.DepthMm});
    const auto Pack=PlanPackTransform(G,T,{true,true,true,true});
    if(Pack.Status!=PackResult::Ready)return Refuse(CutStatus::Unavailable);
    return {CutStatus::Ready,P.Claims,Pack.Graph,P,T};
}
inline CraftDeliveryPlan<DugoutPlan> DeliverDugout(const MaterialClaims& C,const Quartermaster::PackGraph& G,
    const Billet& B,const DugoutOrder& R,std::span<const Quartermaster::StockPiece> Stock,
    std::span<const std::uint64_t> Live,PaddleAccess A,BenchCustody Bench,const Quartermaster::PackNode& Remnant)
{
    using namespace Quartermaster;
    const auto Refuse=[&](CutStatus S){CraftDeliveryPlan<DugoutPlan> P;P.Status=S;P.Claims=C;P.Graph=G;return P;};
    if(!Bench.LocalSupported||!Bench.FreshIds)return Refuse(CutStatus::Denied);
    auto P=PlanDugout(C,B,R,Stock,Live,A);
    if(P.Status!=CutStatus::Ready)return Refuse(P.Status);
    if(!Detail::BilletOnBench(G,B))return Refuse(CutStatus::Conflict);
    const auto& M=P.Geometry;
    if(Remnant.Id!=R.RemnantId||Remnant.Shell.MassGrams!=M.DryRemnants+M.WaterRemnants)return Refuse(CutStatus::Invalid);
    std::int64_t V=0;std::int32_t W=0,D=0;
    for(std::size_t I=0;I<R.Shape.Count;++I){const auto S=R.Shape.Parts[I];V+=std::int64_t(S.LengthMm)*S.OuterWidthMm*S.OuterDepthMm;W=std::max(W,S.OuterWidthMm);D=std::max(D,S.OuterDepthMm);}
    PackTransform T{G.World,Bench.GraphRevision,B.Id,Bench.Support,0,3};
    T.Outputs[0]=Detail::Physical(R.HullId,Bench.Support,M.DryHull+M.WaterHull,V,{B.LengthMm,W,D});
    T.Outputs[1]=Detail::Physical(R.PaddleBlankId,Bench.Support,M.DryPaddle+M.WaterPaddle,Volume(M.PaddleBlank),
        {M.PaddleBlank.LengthMm,M.PaddleBlank.WidthMm,M.PaddleBlank.DepthMm});
    T.Outputs[2]=Remnant;
    const auto Pack=PlanPackTransform(G,T,{true,true,true,true});
    if(Pack.Status!=PackResult::Ready)return Refuse(CutStatus::Unavailable);
    return {CutStatus::Ready,P.Claims,Pack.Graph,P,T};
}
}
