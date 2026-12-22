#pragma once
#include "MaterialCut.h"
#include "QuartermasterRecords.h"

namespace Quartermaster
{
// The same staged full-source claim as MaterialCut, now with a finite batch
// of requested lengths. One whole-source retirement and one set of outputs.
constexpr std::size_t MaxBatchParts=16;
struct BatchPart
{
    std::uint64_t Id=0;
    std::int64_t LengthMm=0;
    bool operator==(const BatchPart&)const=default;
};
struct BatchCutRequest
{
    ClaimOrder Consume{};
    std::uint64_t SourceId=0;
    std::int64_t SourceMm=0,KerfMm=0;
    std::size_t Count=0;
    std::array<BatchPart,MaxBatchParts> Parts{};
    std::uint64_t OffcutId=0;
    bool operator==(const BatchCutRequest&)const=default;
};
struct BatchCutPlan
{
    CutStatus Status=CutStatus::Invalid;
    MaterialClaims Claims{};
    BatchCutRequest Order{};
    std::array<CutOutput,MaxBatchParts> Outputs{};
    CutOutput Offcut{};
    std::int64_t KerfLoss=0;
    bool operator==(const BatchCutPlan&)const=default;
};
inline const MaterialClaim* BatchClaim(const MaterialClaims& C,const BatchCutRequest& R)
{return CutClaim(C,{R.Consume,R.SourceId,R.SourceMm});}
inline bool DeriveBatch(const BatchCutRequest& R,BatchCutPlan& P)
{
    if(!ValidClaimOrder(R.Consume)||R.Consume.Step!=ClaimStep::Consume||!R.SourceId||
        !R.Count||R.Count>MaxBatchParts||R.OffcutId==R.SourceId)return false;
    std::array<std::int64_t,MaxBatchParts> Lengths{};
    for(std::size_t I=0;I<R.Count;++I) {
        const auto& Part=R.Parts[I];
        if(!Part.Id||Part.Id==R.SourceId||Part.Id==R.OffcutId||Part.LengthMm<=0)return false;
        for(std::size_t J=0;J<I;++J)if(R.Parts[J].Id==Part.Id)return false;
        Lengths[I]=Part.LengthMm;
    }
    for(std::size_t I=R.Count;I<MaxBatchParts;++I)if(R.Parts[I]!=BatchPart{})return false;
    const auto B=PlanLinearCut(R.SourceMm,{Lengths.data(),R.Count},R.KerfMm);
    if(!B.Valid||(B.Offcut>0)!=bool(R.OffcutId))return false;
    P.Order=R;P.KerfLoss=B.KerfLoss;
    P.Offcut=B.Offcut?CutOutput{R.OffcutId,R.SourceId,B.Offcut}:CutOutput{};
    for(std::size_t I=0;I<R.Count;++I)P.Outputs[I]={R.Parts[I].Id,R.SourceId,R.Parts[I].LengthMm};
    return true;
}
inline bool ValidBatchCut(const BatchCutPlan& P)
{
    if(P.Status!=CutStatus::Ready||!ValidClaims(P.Claims)||P.Claims.Last!=P.Order.Consume)return false;
    const auto* Claim=BatchClaim(P.Claims,P.Order);
    BatchCutPlan D;
    return Claim&&Claim->Status==ClaimStatus::Consumed&&DeriveBatch(P.Order,D)&&
        D.Outputs==P.Outputs&&D.Offcut==P.Offcut&&D.KerfLoss==P.KerfLoss;
}
inline BatchCutPlan PlanBatchCut(const MaterialClaims& C,const BatchCutRequest& R,
    std::span<const StockPiece> Stock,std::span<const std::uint64_t> Live,bool Authorized,
    const BatchCutPlan* Prior=nullptr)
{
    const auto Refuse=[&](CutStatus S){BatchCutPlan P;P.Claims=C;P.Status=S;return P;};
    if(!Authorized||R.Consume.World!=C.World)return Refuse(CutStatus::Denied);
    if(!ValidClaims(C)||Stock.size()>256||Live.size()>256)return Refuse(CutStatus::Invalid);
    const auto Has=[&](std::uint64_t Id){return std::find(Live.begin(),Live.end(),Id)!=Live.end();};
    for(std::size_t I=0;I<Live.size();++I)
        if(!Live[I]||std::find(Live.begin(),Live.begin()+I,Live[I])!=Live.begin()+I)return Refuse(CutStatus::Invalid);
    BatchCutPlan P;
    if(!DeriveBatch(R,P))return Refuse(CutStatus::Invalid);
    if(R.Consume.Sequence==C.Last.Sequence) {
        if(!Prior||!ValidBatchCut(*Prior)||Prior->Claims!=C||Prior->Order!=R||
            Has(R.SourceId)||(R.OffcutId&&!Has(R.OffcutId)))return Refuse(CutStatus::Conflict);
        for(std::size_t I=0;I<R.Count;++I)if(!Has(R.Parts[I].Id))return Refuse(CutStatus::Conflict);
        auto Replayed=*Prior;Replayed.Status=CutStatus::Replay;return Replayed;
    }
    if(!Has(R.SourceId)||(R.OffcutId&&Has(R.OffcutId)))return Refuse(CutStatus::Invalid);
    for(std::size_t I=0;I<R.Count;++I)if(Has(R.Parts[I].Id))return Refuse(CutStatus::Invalid);
    const auto* Claim=BatchClaim(C,R);
    if(!Claim||Claim->Status!=ClaimStatus::Staged)return Refuse(CutStatus::Invalid);
    bool Found=false;
    for(const auto& S:Stock)if(S.Id==R.SourceId) {
        if(Found||S.LengthMm!=R.SourceMm)return Refuse(CutStatus::Invalid);
        Found=true;
    }
    if(!Found)return Refuse(CutStatus::Unavailable);
    P.Claims=C;
    if(UpdateClaims(P.Claims,R.Consume,Stock,true)!=ClaimResult::Applied)return Refuse(CutStatus::Unavailable);
    P.Status=CutStatus::Ready;return P;
}
constexpr std::size_t BatchCutRecordSize=4+ClaimRecordSize+5*8+MaxBatchParts*16;
using BatchCutRecord=std::array<std::uint8_t,BatchCutRecordSize>;
inline BatchCutRecord EncodeBatchCut(const BatchCutPlan& P)
{
    if(!ValidBatchCut(P))return {};
    RecordDetail::Writer<BatchCutRecordSize> B;B.Put(0x31424351,4); // QCB1
    for(auto V:EncodeClaims(P.Claims))B.Put(V,1);
    const auto& R=P.Order;
    B.Put(R.SourceId);B.Put(static_cast<std::uint64_t>(R.SourceMm));B.Put(static_cast<std::uint64_t>(R.KerfMm));
    B.Put(R.OffcutId);B.Put(R.Count);
    for(std::size_t I=0;I<R.Count;++I){B.Put(R.Parts[I].Id);B.Put(static_cast<std::uint64_t>(R.Parts[I].LengthMm));}
    return B.Finish();
}
inline bool DecodeBatchCut(std::span<const std::uint8_t> Bytes,std::uint64_t World,BatchCutPlan& Out)
{
    if(Bytes.size()!=BatchCutRecordSize||!World)return false;
    RecordDetail::Reader B{Bytes};if(B.Get(4)!=0x31424351)return false;
    BatchCutPlan P;
    if(!DecodeClaims(Bytes.subspan(B.At,ClaimRecordSize),World,P.Claims))return false;
    B.At+=ClaimRecordSize;
    BatchCutRequest R;R.Consume=P.Claims.Last;
    R.SourceId=B.Get();R.SourceMm=B.Nonnegative<std::int64_t>();R.KerfMm=B.Nonnegative<std::int64_t>();R.OffcutId=B.Get();
    const auto Count=B.Get();if(Count>MaxBatchParts)return false;
    R.Count=static_cast<std::size_t>(Count);
    for(std::size_t I=0;I<R.Count;++I){R.Parts[I].Id=B.Get();R.Parts[I].LengthMm=B.Nonnegative<std::int64_t>();}
    if(!B.Finish()||!DeriveBatch(R,P))return false;
    P.Status=CutStatus::Ready;
    if(!ValidBatchCut(P))return false;
    Out=P;return true;
}
}
