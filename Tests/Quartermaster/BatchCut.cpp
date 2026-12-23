#include "../../Source/UnwrittenLands/Quartermaster/BatchCut.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    auto c=NewClaims(7);
    const std::array<StockPiece,1> stock{{{10,3000,{},false,true}}};
    Check(UpdateClaims(c,{7,1,0,2,3,ClaimStep::Reserve,10,{0,3000}},stock,true)==ClaimResult::Applied,"reserve board");
    Check(UpdateClaims(c,{7,2,1,2,3,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage board");
    BatchCutRequest r{};r.Consume={7,3,2,2,3,ClaimStep::Consume};r.SourceId=10;r.SourceMm=3000;r.KerfMm=3;r.Count=2;
    r.Parts[0]={11,900};r.Parts[1]={12,900};r.OffcutId=13;
    const std::array<std::uint64_t,1> live{{10}};
    auto p=PlanBatchCut(c,r,stock,live,true);
    Check(p.Status==CutStatus::Ready&&p.Outputs[0].LengthMm==900&&p.Outputs[1].LengthMm==900&&
        p.Offcut.LengthMm==1194&&p.KerfLoss==6,"guide 118 two board lengths");
    BatchCutPlan restored;
    Check(DecodeBatchCut(EncodeBatchCut(p),7,restored)&&restored==p,"batch cut receipt");
    const std::array<std::uint64_t,3> outputs{{11,12,13}};
    Check(PlanBatchCut(restored.Claims,r,{},outputs,true,&restored).Status==CutStatus::Replay,"replay no new pieces");
    auto bad=r;bad.Parts[1].Id=11;
    Check(PlanBatchCut(c,bad,stock,live,true).Status==CutStatus::Invalid,"same output id twice refused");
    bad=r;bad.Parts[1].LengthMm=2200;
    Check(PlanBatchCut(c,bad,stock,live,true).Status==CutStatus::Invalid,"not enough raw length");
    Check(c.Entries[0].Status==ClaimStatus::Staged,"abandoned plan leaves claim and source untouched");
    std::puts("PASS Quartermaster BatchCut: two cuts, conserved offcut, exact durable replay");
}
