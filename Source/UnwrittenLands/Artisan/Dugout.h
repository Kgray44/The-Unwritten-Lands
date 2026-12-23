#pragma once
#include "FirstPaddle.h"
#include "../Quartermaster/CargoBalance.h"
namespace Artisan
{
// Bounded constant-section solids and voids. The first physical model
// uses a conservative surveyed rectangular billet, not raw tree diameter.
// Sections are descriptors for the Driftwood owner, not a separate solver.
struct HullPart
{
    std::int32_t LengthMm=0,OuterWidthMm=0,OuterDepthMm=0,HollowWidthMm=0,HollowDepthMm=0;
    bool operator==(const HullPart&)const=default;
};
struct DugoutShape
{
    std::size_t Count=0;
    std::array<HullPart,32> Parts{};
    std::int32_t PaddleLengthMm=0,PaddleWidthMm=0,PaddleDepthMm=0,MinWallMm=0,MinFloorMm=0,SeatMm=0;
    bool operator==(const DugoutShape&)const=default;
};
struct DugoutAssessment
{
    FitStatus Status=FitStatus::Invalid;
    std::int64_t DryHull=0,DryPaddle=0,DryRemnants=0,WaterHull=0,WaterPaddle=0,WaterRemnants=0;
    double ExteriorM3=0,InteriorM3=0;
    Quartermaster::BodyMass Hull{};
    Billet PaddleBlank{}; // Id remains zero until the host assigns unique custody.
};
inline DugoutAssessment AssessDugout(const Billet& B,const DugoutShape& D,bool Allowed)
{
    if(!Allowed)return {FitStatus::Denied};
    if(!ValidBillet(B)||D.Count<3||D.Count>D.Parts.size()||D.MinWallMm<20||D.MinWallMm>100||
       D.MinFloorMm<25||D.MinFloorMm>100||D.PaddleLengthMm<1100||D.PaddleLengthMm>1800||D.PaddleLengthMm>B.LengthMm||
       D.PaddleWidthMm<100||D.PaddleWidthMm>=B.WidthMm||D.PaddleDepthMm<25||D.PaddleDepthMm>B.DepthMm)return {};
    if(!B.InteriorKnown)return {FitStatus::Unknown};
    // Until a local shaped defect model is admitted, do not assume an
    // observed defect disappears in carving.
    for(const auto& F:B.Defects)if(F!=Defect{})return {FitStatus::Defect};
    std::int64_t Outer=0,Void=0,At=0;
    std::array<double,3> M{},I{};bool Seat=false;
    const auto Box=[&](double V,double X,double Z,double L,double W,double H){
        M[0]+=V*X;M[2]+=V*Z;
        I[0]+=V*((W*W+H*H)/12.+Z*Z);
        I[1]+=V*((L*L+H*H)/12.+X*X+Z*Z);
        I[2]+=V*((L*L+W*W)/12.+X*X);
    };
    // Extra 5 mm separation allowance between the side paddle stock and hull.
    for(std::size_t N=0;N<D.Count;++N){
        const auto& S=D.Parts[N];
        if(S.LengthMm<=0||S.LengthMm>B.LengthMm-At||S.OuterWidthMm<=0||S.OuterDepthMm<=0||
           S.HollowWidthMm<0||S.HollowDepthMm<0)return {};
        if(S.OuterWidthMm>B.WidthMm-D.PaddleWidthMm-5||S.OuterDepthMm>B.DepthMm)return {FitStatus::DoesNotFit};
        if(bool(S.HollowWidthMm)!=bool(S.HollowDepthMm))return {};
        if(S.HollowWidthMm&&(N==0||N+1==D.Count||S.HollowWidthMm>S.OuterWidthMm-2*D.MinWallMm||
            S.HollowDepthMm>S.OuterDepthMm-D.MinFloorMm))return {FitStatus::DoesNotFit};
        const auto O=std::int64_t(S.LengthMm)*S.OuterWidthMm*S.OuterDepthMm;
        const auto V=std::int64_t(S.LengthMm)*S.HollowWidthMm*S.HollowDepthMm;
        Outer+=O;Void+=V;
        const auto X=(At+S.LengthMm*.5-B.LengthMm*.5)/1000.;
        Box(double(O),X,S.OuterDepthMm/2000.,S.LengthMm/1000.,S.OuterWidthMm/1000.,S.OuterDepthMm/1000.);
        if(V){
            Box(-double(V),X,(S.OuterDepthMm-S.HollowDepthMm*.5)/1000.,S.LengthMm/1000.,S.HollowWidthMm/1000.,S.HollowDepthMm/1000.);
            if(D.SeatMm>=At+250 && D.SeatMm<=At+S.LengthMm-250 && S.HollowWidthMm>=400 && S.HollowDepthMm>=200)Seat=true;
        }
        At+=S.LengthMm;
    }
    for(std::size_t N=D.Count;N<D.Parts.size();++N)if(D.Parts[N]!=HullPart{})return {};
    if(At!=B.LengthMm||!Seat||Void<=0||Void>=Outer)return {FitStatus::DoesNotFit};
    const auto Solid=Outer-Void,Stock=Volume(B),Paddle=std::int64_t(D.PaddleLengthMm)*D.PaddleWidthMm*D.PaddleDepthMm;
    if(Solid+Paddle>Stock)return {};
    const auto Water=WaterGrams(B);
    DugoutAssessment R; R.Status=FitStatus::Ready;
    R.DryHull=B.DryGrams*Solid/Stock;R.DryPaddle=B.DryGrams*Paddle/Stock;R.DryRemnants=B.DryGrams-R.DryHull-R.DryPaddle;
    R.WaterHull=Water*Solid/Stock;R.WaterPaddle=Water*Paddle/Stock;R.WaterRemnants=Water-R.WaterHull-R.WaterPaddle;
    R.ExteriorM3=Outer/1.e9;R.InteriorM3=Void/1.e9;
    R.Hull.Kg=(R.DryHull+R.WaterHull)/1000.;
    for(std::size_t K=0;K<3;++K)R.Hull.CenterM[K]=M[K]/Solid;
    const auto X=R.Hull.CenterM[0],Z=R.Hull.CenterM[2];
    R.Hull.DiagonalKgM2={R.Hull.Kg*(I[0]/Solid-Z*Z),R.Hull.Kg*(I[1]/Solid-X*X-Z*Z),R.Hull.Kg*(I[2]/Solid-X*X)};
    R.PaddleBlank={B.World,0,B.Revision,D.PaddleLengthMm,D.PaddleWidthMm,D.PaddleDepthMm,R.DryPaddle,B.MoisturePpm,true,{},R.WaterPaddle};
    if(!Quartermaster::BodyValid(R.Hull)||R.DryPaddle<=0)return {};
    return R;
}
struct DugoutOrder
{
    ClaimOrder Consume{};
    std::uint64_t SourceRevision=0,HullId=0,PaddleBlankId=0,RemnantId=0;
    DugoutShape Shape{};
    bool operator==(const DugoutOrder&)const=default;
};
struct DugoutPlan
{
    CutStatus Status=CutStatus::Invalid;
    MaterialClaims Claims{};
    Billet Source{};
    DugoutOrder Request{};
    DugoutAssessment Geometry{};
};
// Whole source, one staged Quartermaster claim. The host assigns all IDs,
// persists the complete shape and exact output budgets and retires the
// source in the same custody transaction. No hull or paddle spawned here.
inline DugoutPlan PlanDugout(const MaterialClaims& C,const Billet& B,const DugoutOrder& R,
    std::span<const Quartermaster::StockPiece> Stock,std::span<const std::uint64_t> Live,
    PaddleAccess Access,const DugoutPlan* Prior=nullptr)
{
    using namespace Quartermaster;
    const auto Refuse=[&](CutStatus S){DugoutPlan P;P.Status=S;P.Claims=C;return P;};
    if(!Access.Authorized||!Access.ToolReady||!Access.OutputReady||C.World!=B.World||R.Consume.World!=B.World)return Refuse(CutStatus::Denied);
    if(!ValidClaims(C)||!ValidBillet(B)||R.SourceRevision!=B.Revision||!ValidClaimOrder(R.Consume)||
       R.Consume.Step!=ClaimStep::Consume||Live.size()>256||Stock.size()>256)return Refuse(CutStatus::Invalid);
    const std::array<std::uint64_t,3> Ids{R.HullId,R.PaddleBlankId,R.RemnantId};
    for(std::size_t I=0;I<Ids.size();++I)if(!Ids[I]||Ids[I]==B.Id||
        std::find(Ids.begin(),Ids.begin()+I,Ids[I])!=Ids.begin()+I)return Refuse(CutStatus::Invalid);
    const auto Has=[&](auto Id){return std::find(Live.begin(),Live.end(),Id)!=Live.end();};
    for(std::size_t I=0;I<Live.size();++I)if(!Live[I]||
        std::find(Live.begin(),Live.begin()+I,Live[I])!=Live.begin()+I)return Refuse(CutStatus::Invalid);
    auto G=AssessDugout(B,R.Shape,true);
    if(G.Status!=FitStatus::Ready||G.DryRemnants<=0)return Refuse(CutStatus::Invalid);
    G.PaddleBlank.Id=R.PaddleBlankId;G.PaddleBlank.Revision=1;
    const auto* Claim=CutClaim(C,{R.Consume,B.Id,B.LengthMm});
    if(!Claim)return Refuse(CutStatus::Unavailable);
    if(C.Last.Sequence==R.Consume.Sequence){
        if(!Prior||Prior->Status!=CutStatus::Ready||Prior->Claims!=C||Prior->Source!=B||Prior->Request!=R||
           C.Last!=R.Consume||Claim->Status!=ClaimStatus::Consumed||Has(B.Id)||
           !std::all_of(Ids.begin(),Ids.end(),Has))return Refuse(CutStatus::Conflict);
        return {CutStatus::Replay,C,B,R,G};
    }
    if(!Has(B.Id)||std::any_of(Ids.begin(),Ids.end(),Has)||Claim->Status!=ClaimStatus::Staged)return Refuse(CutStatus::Unavailable);
    bool Found=false;
    for(const auto& S:Stock)if(S.Id==B.Id){if(Found||S.LengthMm!=B.LengthMm)return Refuse(CutStatus::Invalid);Found=true;}
    if(!Found)return Refuse(CutStatus::Unavailable);
    auto N=C;
    if(UpdateClaims(N,R.Consume,Stock,true)!=ClaimResult::Applied)return Refuse(CutStatus::Unavailable);
    return {CutStatus::Ready,N,B,R,G};
}
}
