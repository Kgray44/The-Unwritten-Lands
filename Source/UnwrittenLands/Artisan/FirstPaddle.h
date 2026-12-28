#pragma once
#include "../Quartermaster/MaterialCut.h"
#include "../Quartermaster/MaterialMoisture.h"
#include <array>
#include <cmath>

namespace Artisan
{
using Quartermaster::CutStatus;
using Quartermaster::MaterialClaims;
using Quartermaster::ClaimOrder;
// Survey data supplied by the authority, not generated from a rendered mesh.
// Axis X is blade tip to grip; Y is across the rectangular sound billet.
struct Defect
{
    std::int32_t BeginMm=0,EndMm=0,LeftMm=0,RightMm=0;
    bool operator==(const Defect&) const=default;
};
struct Billet
{
    std::uint64_t World=0,Id=0,Revision=0;
    std::int32_t LengthMm=0,WidthMm=0,DepthMm=0;
    std::int64_t DryGrams=0,MoisturePpm=0;
    bool InteriorKnown=false;
    std::array<Defect,8> Defects{};
    std::int64_t ExactWaterGrams=-1; // inherited integer partition; -1 derives from initial measured ratio
    bool operator==(const Billet&) const=default;
};
// Bounded readouts on a freely editable billet. Zero volume and negative
// water mark unavailable data; zero water is a legitimate dry observation.
inline std::int64_t Volume(const Billet& B)
{
    if(B.LengthMm<=0||B.LengthMm>5000||B.WidthMm<=0||B.WidthMm>1000||
       B.DepthMm<=0||B.DepthMm>1000)return 0;
    return std::int64_t(B.LengthMm)*B.WidthMm*B.DepthMm;
}
inline std::int64_t WaterGrams(const Billet& B)
{
    if(B.DryGrams<=0||B.DryGrams>10000000||!Quartermaster::MoisturePpmValid(B.MoisturePpm)||
       B.ExactWaterGrams < -1)return -1;
    const auto Derived=(B.DryGrams*B.MoisturePpm+500000)/1000000;
    if(B.ExactWaterGrams<0)return Derived;
    if(B.ExactWaterGrams>B.DryGrams*2+2||std::abs(B.ExactWaterGrams-Derived)>2)return -1;
    return B.ExactWaterGrams;
}
inline bool ValidBillet(const Billet& B)
{
    if(!B.World||!B.Id||!B.Revision||B.LengthMm<500||B.LengthMm>5000||
       B.WidthMm<40||B.WidthMm>1000||B.DepthMm<10||B.DepthMm>1000||
       B.DryGrams<=0||B.DryGrams>10000000||!Quartermaster::MoisturePpmValid(B.MoisturePpm))return false;
    // A supported range of game timber density (kg/m^3), no species strength rating.
    if(WaterGrams(B)<0)return false;
    const double Density=1.e6*B.DryGrams/Volume(B);
    if(Density<100.||Density>1500.)return false;
    for(const auto& D:B.Defects)if(D!=Defect{}&&(D.BeginMm<0||D.EndMm<=D.BeginMm||D.EndMm>B.LengthMm||
        D.LeftMm<0||D.RightMm<=D.LeftMm||D.RightMm>B.WidthMm))return false;
    return true;
}
struct PaddlePart
{
    std::int32_t LengthMm=0,WidthMm=0,DepthMm=0;
    bool operator==(const PaddlePart&) const=default;
};
struct PaddleShape
{
    std::size_t Count=0;
    std::array<PaddlePart,16> Parts{};
    std::int32_t StripMm=0,MarginMm=0; // intact full-length strip, tool allowance on both sides
    bool operator==(const PaddleShape&) const=default;
};
inline PaddleShape DefaultPaddle(const Billet& B)
{
    if(!ValidBillet(B)||B.LengthMm<1100||B.LengthMm>1800||B.WidthMm<100||B.DepthMm<25)return {};
    const auto Width=std::min(150,B.WidthMm-24);
    PaddleShape P;P.Count=4;P.StripMm=B.WidthMm-Width-8;P.MarginMm=3;
    P.Parts[0]={400,Width,12};P.Parts[1]={100,45,20};
    P.Parts[2]={B.LengthMm-600,30,25};P.Parts[3]={100,60,25};
    return P;
}
enum class FitStatus : std::uint8_t {Ready,Denied,Unknown,Defect,DoesNotFit,Invalid};
struct PaddleAssessment
{
    FitStatus Status=FitStatus::Invalid;
    std::int64_t DryOutput=0,DryOffcut=0,DryWaste=0,WaterOutput=0,WaterOffcut=0,WaterWaste=0;
    std::int32_t OffcutWidthMm=0;
    double BladeAreaM2=0,CenterM=0,SwingKgM2=0,MassKg=0;
    bool operator==(const PaddleAssessment&)const=default;
};
inline PaddleAssessment AssessPaddle(const Billet& B,const PaddleShape& P,bool Allowed)
{
    if(!Allowed)return {FitStatus::Denied};
    if(!ValidBillet(B)||P.Count<4||P.Count>P.Parts.size()||P.StripMm<0||P.StripMm>B.WidthMm||
       P.MarginMm<2||P.MarginMm>20)return {};
    if(!B.InteriorKnown)return {FitStatus::Unknown};
    std::int64_t V=0,At=0;double Moment=0,RawI=0;
    // The carved paddle is a contiguous series of rectangular sections, a
    // conservative first pattern, not an arbitrary organic mesh.
    const auto Usable=B.WidthMm-P.StripMm;
    for(std::size_t I=0;I<P.Count;++I){
        const auto& S=P.Parts[I];
        if(S.LengthMm<=0||S.LengthMm>B.LengthMm-At||S.WidthMm<=0||S.DepthMm<=0)return {};
        if(S.WidthMm>Usable-2*P.MarginMm||S.DepthMm>B.DepthMm)return {FitStatus::DoesNotFit};
        const std::int32_t L=(Usable-S.WidthMm)/2,R=L+S.WidthMm;
        for(const auto& D:B.Defects)if(D!=Defect{}&&D.BeginMm<At+S.LengthMm&&D.EndMm>At&&
             D.LeftMm<R+P.MarginMm&&D.RightMm>L-P.MarginMm)return {FitStatus::Defect};
        const auto DV=std::int64_t(S.LengthMm)*S.WidthMm*S.DepthMm;
        const double X=(At+S.LengthMm*.5)/1000.;
        V+=DV;Moment+=DV*X;RawI+=DV*(X*X+(std::pow(S.LengthMm/1000.,2)+std::pow(S.WidthMm/1000.,2))/12.);
        At+=S.LengthMm;
    }
    for(std::size_t I=P.Count;I<P.Parts.size();++I)if(P.Parts[I]!=PaddlePart{})return {};
    if(At!=B.LengthMm||P.Parts[0].LengthMm<250||P.Parts[0].WidthMm<70||
       P.Parts[0].DepthMm<8||P.Parts[P.Count-1].WidthMm<45||
       P.Parts[P.Count-2].WidthMm<25||P.Parts[P.Count-2].DepthMm<20)return {FitStatus::DoesNotFit};
    const auto Total=Volume(B),Off=std::int64_t(P.StripMm)*B.DepthMm*B.LengthMm;
    if(V<=0||V+Off>Total)return {};
    // All rounding residual stays in waste; bounded products < 5e16.
    const auto Water=WaterGrams(B);
    PaddleAssessment A;A.Status=FitStatus::Ready;
    A.DryOutput=B.DryGrams*V/Total; A.DryOffcut=B.DryGrams*Off/Total;
    A.DryWaste=B.DryGrams-A.DryOutput-A.DryOffcut;
    A.WaterOutput=Water*V/Total;A.WaterOffcut=Water*Off/Total;A.WaterWaste=Water-A.WaterOutput-A.WaterOffcut;
    if(A.DryOutput<=0||(Off&&A.DryOffcut<=0))return {};
    A.OffcutWidthMm=P.StripMm;
    A.BladeAreaM2=double(P.Parts[0].LengthMm)*P.Parts[0].WidthMm/1.e6;
    A.MassKg=(A.DryOutput+A.WaterOutput)/1000.;
    A.CenterM=Moment/V;
    // Transverse swing about the grip end; physical geometry, not a speed bonus.
    const auto Grip=B.LengthMm/1000.;
    A.SwingKgM2=A.MassKg*(RawI/V-2*Grip*A.CenterM+Grip*Grip);
    return A;
}
struct PaddleOrder
{
    ClaimOrder Consume{};
    std::uint64_t SourceRevision=0,PaddleId=0,OffcutId=0;
    PaddleShape Shape{};
    bool operator==(const PaddleOrder&)const=default;
};
struct PaddleAccess {bool Authorized=false,ToolReady=false,OutputReady=false;};
struct PaddlePlan
{
    CutStatus Status=CutStatus::Invalid;
    MaterialClaims Claims{};
    Billet Source{};
    PaddleOrder Request{};
    PaddleAssessment Geometry{};
};
inline PaddlePlan PlanPaddle(const MaterialClaims& C,const Billet& B,const PaddleOrder& R,
    std::span<const Quartermaster::StockPiece> Stock,std::span<const std::uint64_t> Live,
    PaddleAccess Access,const PaddlePlan* Prior=nullptr)
{
    using namespace Quartermaster;
    const auto Refuse=[&](CutStatus Status){PaddlePlan X;X.Status=Status;X.Claims=C;return X;};
    if(!Access.Authorized||!Access.ToolReady||!Access.OutputReady||C.World!=B.World||R.Consume.World!=B.World)
        return Refuse(CutStatus::Denied);
    if(!ValidClaims(C)||!ValidBillet(B)||R.SourceRevision!=B.Revision||!ValidClaimOrder(R.Consume)||
       R.Consume.Step!=ClaimStep::Consume||!R.PaddleId||R.PaddleId==B.Id||R.OffcutId==B.Id||
       R.OffcutId==R.PaddleId||Live.size()>256||Stock.size()>256)return Refuse(CutStatus::Invalid);
    const auto Has=[&](auto Id){return std::find(Live.begin(),Live.end(),Id)!=Live.end();};
    for(std::size_t I=0;I<Live.size();++I)if(!Live[I]||
        std::find(Live.begin(),Live.begin()+I,Live[I])!=Live.begin()+I)return Refuse(CutStatus::Invalid);
    const auto G=AssessPaddle(B,R.Shape,true);
    if(G.Status!=FitStatus::Ready||(G.OffcutWidthMm>0)!=bool(R.OffcutId))return Refuse(CutStatus::Invalid);
    const auto* Claim=CutClaim(C,{R.Consume,B.Id,B.LengthMm});
    if(!Claim)return Refuse(CutStatus::Unavailable);
    if(C.Last.Sequence==R.Consume.Sequence){
        if(!Prior||Prior->Status!=CutStatus::Ready||Prior->Claims!=C||Prior->Source!=B||Prior->Request!=R||
            C.Last!=R.Consume||Prior->Geometry!=G||Claim->Status!=ClaimStatus::Consumed||
            Has(B.Id)||!Has(R.PaddleId)||(R.OffcutId&&!Has(R.OffcutId)))return Refuse(CutStatus::Conflict);
        auto X=*Prior;X.Status=CutStatus::Replay;return X;
    }
    if(!Has(B.Id)||Has(R.PaddleId)||(R.OffcutId&&Has(R.OffcutId))||Claim->Status!=ClaimStatus::Staged)
        return Refuse(CutStatus::Unavailable);
    bool Found=false;
    for(const auto& S:Stock)if(S.Id==B.Id){
        if(Found||S.LengthMm!=B.LengthMm)return Refuse(CutStatus::Invalid);
        Found=true;
    }
    if(!Found)return Refuse(CutStatus::Unavailable);
    auto N=C;
    if(UpdateClaims(N,R.Consume,Stock,true)!=ClaimResult::Applied)return Refuse(CutStatus::Unavailable);
    return {CutStatus::Ready,N,B,R,G};
}
}
