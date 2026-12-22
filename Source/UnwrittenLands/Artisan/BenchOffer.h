#pragma once
#include "MaterialChoice.h"
#include "../UI/WayfinderII/FieldOffer.h"
namespace Artisan
{
struct BenchFocus{std::uint64_t Fixture=0,Actor=0;PaddleAccess Access{};bool Reachable=false;};
struct BenchOffer
{
    bool Visible=false,Ready=false;
    const char* Caption="";
    std::uint64_t Fixture=0,Actor=0,Source=0,SourceRevision=0,Frame=0;
    PaddleShape Shape{};
    FitStatus Reason=FitStatus::Invalid;
};
inline BenchOffer PaintBench(const Billet& B,const BenchFocus& F,std::uint64_t Frame)
{
    if(!F.Fixture||!F.Actor||!Frame||!F.Reachable||!F.Access.Authorized||!B.Id)return {};
    const auto Suggested=SuggestPaddle(B,true);
    if(!F.Access.ToolReady||!F.Access.OutputReady)return {true,false,!F.Access.ToolReady?"Find a carving tool":"Clear the offcut shelf",
        F.Fixture,F.Actor,B.Id,B.Revision,Frame,{},FitStatus::Denied};
    if(!Suggested.Valid){
        const auto G=AssessPaddle(B,DefaultPaddle(B),true);
        return {true,false,"Inspect another blank",F.Fixture,F.Actor,B.Id,B.Revision,Frame,{},G.Status};
    }
    return {true,true,"Make a paddle",F.Fixture,F.Actor,B.Id,B.Revision,Frame,Suggested.Shape,FitStatus::Ready};
}
inline PaddlePlan SubmitBench(const BenchOffer& Seen,const Billet& Now,const BenchFocus& Fresh,std::uint64_t Frame,
    const MaterialClaims& Claims,const PaddleOrder& Order,std::span<const Quartermaster::StockPiece> Stock,
    std::span<const std::uint64_t> Live)
{
    const auto Deny=[&](CutStatus Status){PaddlePlan P;P.Status=Status;P.Claims=Claims;return P;};
    if(!Seen.Visible||!Seen.Ready||Seen.Actor!=Fresh.Actor||Seen.Fixture!=Fresh.Fixture||Seen.Source!=Now.Id)
        return Deny(CutStatus::Denied);
    const WayfinderII::FieldOffer Router{Seen.Frame,Seen.Visible,false,true};
    if(Router.Check(Frame,false,true,false,true)!=WayfinderII::FieldOffer::Route::Submit||
        Seen.SourceRevision!=Now.Revision||Seen.Shape!=Order.Shape)return Deny(CutStatus::Invalid);
    const auto Current=PaintBench(Now,Fresh,Frame);
    if(!Current.Ready||Current.Shape!=Seen.Shape)return Deny(CutStatus::Denied);
    return PlanPaddle(Claims,Now,Order,Stock,Live,Fresh.Access);
}
}
