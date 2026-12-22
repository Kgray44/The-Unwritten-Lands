#pragma once

#include "MaterialClaims.h"
#include <algorithm>

namespace Quartermaster
{
// Fully reserved source-piece transformation. The host must atomically retire
// SourceId from custody, install the returned output IDs and persist Claims/
// receipt in its existing journey transaction. No separate world store here.
struct CutRequest
{
    ClaimOrder Consume{};
    std::uint64_t SourceId=0;
    std::int64_t SourceMm=0,FinishedMm=0,KerfMm=0;
    std::uint64_t FinishedId=0,OffcutId=0;
    bool operator==(const CutRequest&) const = default;
};
struct CutOutput
{
    std::uint64_t Id=0,Parent=0;
    std::int64_t LengthMm=0;
    bool operator==(const CutOutput&) const = default;
};
enum class CutStatus : std::uint8_t { Ready, Replay, Conflict, Denied, Invalid, Unavailable };
struct CutPlan
{
    CutStatus Status=CutStatus::Invalid;
    MaterialClaims Claims{};
    CutRequest Order{};
    CutOutput Piece{},Offcut{};
    std::int64_t KerfLoss=0;
    bool operator==(const CutPlan&) const = default;
};
inline bool DeriveCut(const CutRequest& R,CutPlan& P)
{
    if (!ValidClaimOrder(R.Consume) || R.Consume.Step!=ClaimStep::Consume ||
        !R.SourceId || !R.FinishedId || R.FinishedId==R.SourceId ||
        R.OffcutId==R.FinishedId || R.OffcutId==R.SourceId) return false;
    const std::array<std::int64_t,1> Sizes{{R.FinishedMm}};
    const auto B=PlanLinearCut(R.SourceMm,Sizes,R.KerfMm);
    if (!B.Valid || (B.Offcut>0)!=bool(R.OffcutId)) return false;
    P.Order=R;
    P.Piece={R.FinishedId,R.SourceId,B.Finished};
    P.Offcut=B.Offcut?CutOutput{R.OffcutId,R.SourceId,B.Offcut}:CutOutput{};
    P.KerfLoss=B.KerfLoss;
    return true;
}
inline const MaterialClaim* CutClaim(const MaterialClaims& C,const CutRequest& R)
{
    for (const auto& E:C.Entries)
        if (E.Id==R.Consume.Id && E.Project==R.Consume.Project &&
            E.Piece==R.SourceId && E.Part==Segment{0,R.SourceMm}) return &E;
    return nullptr;
}
inline bool ValidCutReceipt(const CutPlan& P)
{
    if (P.Status!=CutStatus::Ready || !ValidClaims(P.Claims) || P.Claims.Last!=P.Order.Consume) return false;
    const auto* Claim=CutClaim(P.Claims,P.Order);
    if (!Claim || Claim->Status!=ClaimStatus::Consumed) return false;
    CutPlan D;
    return DeriveCut(P.Order,D) && D.Piece==P.Piece && D.Offcut==P.Offcut && D.KerfLoss==P.KerfLoss;
}
inline CutPlan PlanMaterialCut(const MaterialClaims& Claims,const CutRequest& R,
    std::span<const StockPiece> Stock,std::span<const std::uint64_t> LiveIds,
    bool Authorized,const CutPlan* Prior=nullptr)
{
    const auto Refuse=[&](CutStatus S){CutPlan P;P.Claims=Claims;P.Status=S;return P;};
    if (!Authorized || R.Consume.World!=Claims.World) return Refuse(CutStatus::Denied);
    if (!ValidClaims(Claims) || LiveIds.size()>256 || Stock.size()>256) return Refuse(CutStatus::Invalid);
    const auto Has=[&](std::uint64_t Id){return std::find(LiveIds.begin(),LiveIds.end(),Id)!=LiveIds.end();};
    for (std::size_t I=0;I<LiveIds.size();++I)
        if (!LiveIds[I] || std::find(LiveIds.begin(),LiveIds.begin()+I,LiveIds[I])!=LiveIds.begin()+I)
            return Refuse(CutStatus::Invalid);
    if (R.Consume.Sequence==Claims.Last.Sequence) {
        if (!Prior || !ValidCutReceipt(*Prior) || Prior->Claims!=Claims || Prior->Order!=R)
            return Refuse(CutStatus::Conflict);
        if (Has(R.SourceId) || !Has(R.FinishedId) || (R.OffcutId && !Has(R.OffcutId)))
            return Refuse(CutStatus::Conflict);
        auto P=*Prior; P.Status=CutStatus::Replay; return P;
    }
    CutPlan P;
    if (!DeriveCut(R,P) || !Has(R.SourceId) || Has(R.FinishedId) ||
        (R.OffcutId && Has(R.OffcutId))) return Refuse(CutStatus::Invalid);
    const auto* Claim=CutClaim(Claims,R);
    if (!Claim || Claim->Status!=ClaimStatus::Staged) return Refuse(CutStatus::Invalid);
    bool SourceFound=false;
    for (const auto& S:Stock)
        if (S.Id==R.SourceId) {
            if (SourceFound || S.LengthMm!=R.SourceMm) return Refuse(CutStatus::Invalid);
            SourceFound=true;
        }
    if (!SourceFound) return Refuse(CutStatus::Unavailable);
    P.Claims=Claims;
    if (UpdateClaims(P.Claims,R.Consume,Stock,true)!=ClaimResult::Applied)
        return Refuse(CutStatus::Unavailable);
    P.Status=CutStatus::Ready;
    return P;
}
constexpr std::size_t CutRecordSize=4+ClaimRecordSize+6*8;
using CutRecord=std::array<std::uint8_t,CutRecordSize>;
inline CutRecord EncodeCut(const CutPlan& P)
{
    CutRecord Bytes{};
    if (!ValidCutReceipt(P)) return Bytes;
    std::size_t At=0;
    const auto Put=[&](std::uint64_t V,unsigned N=8){
        for(unsigned I=0;I<N;++I) Bytes[At++]=static_cast<std::uint8_t>(V>>(I*8));
    };
    Put(0x31545543,4); // CUT1
    for(auto B:EncodeClaims(P.Claims)) Bytes[At++]=B;
    const auto& R=P.Order;
    Put(R.SourceId);Put(R.FinishedId);Put(R.OffcutId);
    Put(static_cast<std::uint64_t>(R.SourceMm));Put(static_cast<std::uint64_t>(R.FinishedMm));
    Put(static_cast<std::uint64_t>(R.KerfMm));
    return Bytes;
}
inline bool DecodeCut(std::span<const std::uint8_t> Bytes,std::uint64_t World,CutPlan& Out)
{
    if (Bytes.size()!=CutRecordSize) return false;
    std::size_t At=0;
    const auto Get=[&](unsigned N=8){
        std::uint64_t V=0;for(unsigned I=0;I<N;++I)V|=std::uint64_t(Bytes[At++])<<(I*8);
        return V;
    };
    if(Get(4)!=0x31545543) return false;
    CutPlan P;
    if(!DecodeClaims(Bytes.subspan(At,ClaimRecordSize),World,P.Claims)) return false;
    At+=ClaimRecordSize;
    CutRequest R;
    R.Consume=P.Claims.Last;
    R.SourceId=Get();R.FinishedId=Get();R.OffcutId=Get();
    const auto Read=[&](std::int64_t& V){
        const auto N=Get();
        if(N>static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) return false;
        V=static_cast<std::int64_t>(N);return true;
    };
    if(!Read(R.SourceMm)||!Read(R.FinishedMm)||!Read(R.KerfMm)||!DeriveCut(R,P))return false;
    P.Status=CutStatus::Ready;
    if(!ValidCutReceipt(P))return false;
    Out=P;return true;
}
}
