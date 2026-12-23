#include "../../Source/UnwrittenLands/Quartermaster/MaterialCut.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    auto claims=NewClaims(1);
    const std::array<StockPiece,1> stock{{{10,1000,{},false,true}}};
    Check(UpdateClaims(claims,{1,1,0,2,3,ClaimStep::Reserve,10,{0,1000}},stock,true)==ClaimResult::Applied,"reserve whole board");
    Check(UpdateClaims(claims,{1,2,1,2,3,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage board");
    const auto old=claims;
    const CutRequest order{{1,3,2,2,3,ClaimStep::Consume},10,1000,600,3,11,12};
    const std::array<std::uint64_t,1> live{{10}};
    auto plan=PlanMaterialCut(claims,order,stock,live,true);
    Check(plan.Status==CutStatus::Ready && plan.Piece.LengthMm==600 && plan.Offcut.LengthMm==397,"physical length accounting");
    Check(plan.Piece.Parent==10 && plan.Offcut.Parent==10 && plan.KerfLoss==3,"lineage and loss");
    Check(claims==old,"no source mutation before atomic commit");
    Check(plan.Claims.Entries[0].Status==ClaimStatus::Consumed,"claim consumed with cut");
    auto after=plan.Claims;
    Check(UpdateClaims(after,{1,4,3,4,7,ClaimStep::Reserve,10,{0,1000}},stock,true)==ClaimResult::Unavailable, "consumed interval never allocates again");
    auto record=EncodeCut(plan);
    CutPlan reload;
    Check(DecodeCut(record,1,reload) && reload==plan,"durable receipt");
    auto duplicate=PlanMaterialCut(reload.Claims,order,{},std::array<std::uint64_t,2>{{11,12}},true,&reload);
    Check(duplicate.Status==CutStatus::Replay && duplicate.Piece==plan.Piece && duplicate.Offcut==plan.Offcut,"same receipt, no mint");
    auto altered=order;altered.FinishedMm=599;
    Check(PlanMaterialCut(reload.Claims,altered,{},live,true,&reload).Status==CutStatus::Conflict,"changed replay refused");
    Check(PlanMaterialCut(claims,order,stock,live,false).Status==CutStatus::Denied,"denied transaction no commit");
    altered=order;altered.OffcutId=11;
    Check(PlanMaterialCut(claims,altered,stock,live,true).Status==CutStatus::Invalid,"duplicate output");
    record.back()^=0x80;
    Check(!DecodeCut(record,1,reload) && reload==plan,"invalid record does not overwrite");
    auto invalid=order;invalid.SourceMm=999;
    Check(PlanMaterialCut(claims,invalid,stock,live,true).Status==CutStatus::Invalid,"stale dimensions");
    Check(claims==old,"failed transactions preserve claims");
    std::puts("PASS Quartermaster MaterialCut: reserve/stage/consume, exact material, lineage, replay, reload");
}
