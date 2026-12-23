#pragma once
#include "FirstPaddle.h"
#include "../Quartermaster/QuartermasterRecords.h"
namespace Artisan
{
namespace Detail
{
template<class W> inline void PutBillet(W& Wt,const Billet& B){
    Wt.Put(B.World);Wt.Put(B.Id);Wt.Put(B.Revision);Wt.Put(B.LengthMm);Wt.Put(B.WidthMm);Wt.Put(B.DepthMm);
    Wt.Put(B.DryGrams);Wt.Put(B.MoisturePpm);Wt.Put(B.InteriorKnown,1);Wt.Put(static_cast<std::uint64_t>(B.ExactWaterGrams+1));
    for(const auto& D:B.Defects){Wt.Put(D.BeginMm);Wt.Put(D.EndMm);Wt.Put(D.LeftMm);Wt.Put(D.RightMm);}
}
inline Billet GetBillet(Quartermaster::RecordDetail::Reader& Q){
    Billet B;
    B.World=Q.Get();B.Id=Q.Get();B.Revision=Q.Get();B.LengthMm=Q.Nonnegative<std::int32_t>();
    B.WidthMm=Q.Nonnegative<std::int32_t>();B.DepthMm=Q.Nonnegative<std::int32_t>();B.DryGrams=Q.Nonnegative<std::int64_t>();
    B.MoisturePpm=Q.Nonnegative<std::int64_t>();B.InteriorKnown=Q.Bit();B.ExactWaterGrams=Q.Nonnegative<std::int64_t>()-1;
    for(auto& D:B.Defects){D.BeginMm=Q.Nonnegative<std::int32_t>();D.EndMm=Q.Nonnegative<std::int32_t>();D.LeftMm=Q.Nonnegative<std::int32_t>();D.RightMm=Q.Nonnegative<std::int32_t>();}
    return B;
}
constexpr std::size_t BilletSize=1+8*(9+8*4);
}

// A fixed optional receipt in the Core/QM transaction. Re-derived physical
// properties, no serialized floats, no source grants. Outer save validates
// integrity, live identities and atomic custody before accepting the image.
inline bool ValidPaddleRecord(const PaddlePlan& P){
    using namespace Quartermaster;
    const auto& R=P.Request;const auto& B=P.Source;
    const auto G=AssessPaddle(B,R.Shape,true);
    if(P.Status!=CutStatus::Ready||!ValidClaims(P.Claims)||P.Claims.World!=B.World||
        P.Claims.Last!=R.Consume||R.SourceRevision!=B.Revision||G.Status!=FitStatus::Ready||G!=P.Geometry||
        !R.PaddleId||R.PaddleId==B.Id||R.OffcutId==B.Id||R.OffcutId==R.PaddleId||
        (G.OffcutWidthMm>0)!=bool(R.OffcutId))return false;
    const auto* C=CutClaim(P.Claims,{R.Consume,B.Id,B.LengthMm});
    return C && C->Status==ClaimStatus::Consumed && R.Consume.Step==ClaimStep::Consume;
}
constexpr std::size_t PaddleRecordSize=4+Quartermaster::ClaimRecordSize+1+8*(9+8*4+6+16*3);
using PaddleRecord=std::array<std::uint8_t,PaddleRecordSize>;
inline PaddleRecord EncodePaddle(const PaddlePlan& P){
    if(!ValidPaddleRecord(P))return {};
    Quartermaster::RecordDetail::Writer<PaddleRecordSize> W;
    W.Put(0x32505441,4); // ATP2
    for(auto X:Quartermaster::EncodeClaims(P.Claims))W.Put(X,1);
    const auto& B=P.Source;const auto& R=P.Request;
    Detail::PutBillet(W,B);
    W.Put(R.SourceRevision);W.Put(R.PaddleId);W.Put(R.OffcutId);W.Put(R.Shape.Count);
    W.Put(R.Shape.StripMm);W.Put(R.Shape.MarginMm);
    for(const auto& S:R.Shape.Parts){W.Put(S.LengthMm);W.Put(S.WidthMm);W.Put(S.DepthMm);}
    return W.Finish();
}
inline bool DecodePaddle(std::span<const std::uint8_t> Data,std::uint64_t World,PaddlePlan& Out){
    using namespace Quartermaster;
    if(Data.size()!=PaddleRecordSize||!World)return false;
    RecordDetail::Reader Q{Data};PaddlePlan P;
    if(Q.Get(4)!=0x32505441||!DecodeClaims(Data.subspan(Q.At,ClaimRecordSize),World,P.Claims))return false;
    Q.At+=ClaimRecordSize;
    auto& B=P.Source;auto& R=P.Request;auto& S=R.Shape;
    B=Detail::GetBillet(Q);
    R.Consume=P.Claims.Last;R.SourceRevision=Q.Get();R.PaddleId=Q.Get();R.OffcutId=Q.Get();
    const auto Count=Q.Get();if(Count>S.Parts.size())return false;S.Count=static_cast<std::size_t>(Count);
    S.StripMm=Q.Nonnegative<std::int32_t>();S.MarginMm=Q.Nonnegative<std::int32_t>();
    for(auto& Part:S.Parts){Part.LengthMm=Q.Nonnegative<std::int32_t>();Part.WidthMm=Q.Nonnegative<std::int32_t>();Part.DepthMm=Q.Nonnegative<std::int32_t>();}
    P.Status=CutStatus::Ready;P.Geometry=AssessPaddle(B,S,true);
    if(!Q.Finish()||B.World!=World||!ValidPaddleRecord(P))return false;
    Out=P;return true;
}
}
