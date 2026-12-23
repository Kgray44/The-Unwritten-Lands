#pragma once
#include "Dugout.h"
#include "ArtisanRecords.h"
namespace Artisan
{
inline bool SameDugoutGeometry(const DugoutAssessment& A,const DugoutAssessment& B)
{
    return A.Status==B.Status&&A.DryHull==B.DryHull&&A.DryPaddle==B.DryPaddle&&A.DryRemnants==B.DryRemnants&&
        A.WaterHull==B.WaterHull&&A.WaterPaddle==B.WaterPaddle&&A.WaterRemnants==B.WaterRemnants&&
        A.ExteriorM3==B.ExteriorM3&&A.InteriorM3==B.InteriorM3&&A.Hull.Kg==B.Hull.Kg&&A.Hull.CenterM==B.Hull.CenterM&&
        A.Hull.DiagonalKgM2==B.Hull.DiagonalKgM2&&A.PaddleBlank==B.PaddleBlank;
}
inline bool ValidDugoutRecord(const DugoutPlan& P)
{
    if(P.Status!=CutStatus::Ready)return false;
    const auto& R=P.Request;
    const std::array<std::uint64_t,3> Live{R.HullId,R.PaddleBlankId,R.RemnantId};
    const auto Replay=PlanDugout(P.Claims,P.Source,R,{},Live,{true,true,true},&P);
    return Replay.Status==CutStatus::Replay&&SameDugoutGeometry(Replay.Geometry,P.Geometry);
}
constexpr std::size_t DugoutRecordSize=4+Quartermaster::ClaimRecordSize+Detail::BilletSize+8*(11+32*5);
using DugoutRecord=std::array<std::uint8_t,DugoutRecordSize>;
inline DugoutRecord EncodeDugout(const DugoutPlan& P)
{
    if(!ValidDugoutRecord(P))return {};
    Quartermaster::RecordDetail::Writer<DugoutRecordSize> W;W.Put(0x31445441,4); // ATD1
    for(auto V:Quartermaster::EncodeClaims(P.Claims))W.Put(V,1);
    Detail::PutBillet(W,P.Source);
    const auto& R=P.Request;const auto& S=R.Shape;
    W.Put(R.SourceRevision);W.Put(R.HullId);W.Put(R.PaddleBlankId);W.Put(R.RemnantId);W.Put(S.Count);
    W.Put(S.PaddleLengthMm);W.Put(S.PaddleWidthMm);W.Put(S.PaddleDepthMm);W.Put(S.MinWallMm);W.Put(S.MinFloorMm);W.Put(S.SeatMm);
    for(const auto& H:S.Parts){W.Put(H.LengthMm);W.Put(H.OuterWidthMm);W.Put(H.OuterDepthMm);W.Put(H.HollowWidthMm);W.Put(H.HollowDepthMm);}
    return W.Finish();
}
inline bool DecodeDugout(std::span<const std::uint8_t> Data,std::uint64_t World,DugoutPlan& Out)
{
    using namespace Quartermaster;
    if(!World||Data.size()!=DugoutRecordSize)return false;
    RecordDetail::Reader Q{Data};DugoutPlan P;
    if(Q.Get(4)!=0x31445441||!DecodeClaims(Data.subspan(Q.At,ClaimRecordSize),World,P.Claims))return false;
    Q.At+=ClaimRecordSize;P.Source=Detail::GetBillet(Q);
    auto& R=P.Request;auto& S=R.Shape;R.Consume=P.Claims.Last;
    R.SourceRevision=Q.Get();R.HullId=Q.Get();R.PaddleBlankId=Q.Get();R.RemnantId=Q.Get();
    const auto Count=Q.Get();if(Count>S.Parts.size())return false;S.Count=static_cast<std::size_t>(Count);
    S.PaddleLengthMm=Q.Nonnegative<std::int32_t>();S.PaddleWidthMm=Q.Nonnegative<std::int32_t>();S.PaddleDepthMm=Q.Nonnegative<std::int32_t>();
    S.MinWallMm=Q.Nonnegative<std::int32_t>();S.MinFloorMm=Q.Nonnegative<std::int32_t>();S.SeatMm=Q.Nonnegative<std::int32_t>();
    for(auto& H:S.Parts){H.LengthMm=Q.Nonnegative<std::int32_t>();H.OuterWidthMm=Q.Nonnegative<std::int32_t>();H.OuterDepthMm=Q.Nonnegative<std::int32_t>();H.HollowWidthMm=Q.Nonnegative<std::int32_t>();H.HollowDepthMm=Q.Nonnegative<std::int32_t>();}
    if(!Q.Finish()||P.Source.World!=World)return false;
    P.Geometry=AssessDugout(P.Source,S,true);P.Geometry.PaddleBlank.Id=R.PaddleBlankId;P.Geometry.PaddleBlank.Revision=1;P.Status=CutStatus::Ready;
    if(!ValidDugoutRecord(P))return false;
    Out=P;return true;
}
}
