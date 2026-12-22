#include "../../Source/UnwrittenLands/Artisan/HistoricalCraft.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Billet b{1,10,4,1400,200,40,5600,250000,true,{}};
    const std::array<StockPiece,1> source{{{10,1400,{},false,true}}};
    const std::array<std::uint64_t,1> live{{10}};
    auto c=NewClaims(1);
    Check(UpdateClaims(c,{1,1,0,2,3,ClaimStep::Reserve,10,{0,1400}},source,true)==ClaimResult::Applied,"reserve");
    Check(UpdateClaims(c,{1,2,1,2,3,ClaimStep::Stage},source,true)==ClaimResult::Applied,"stage");
    PaddleOrder o{{1,3,2,2,3,ClaimStep::Consume},4,11,12,DefaultPaddle(b)};
    auto output=PlanPaddle(c,b,o,source,live,{true,true,true});
    Check(output.Status==CutStatus::Ready,"craft");
    auto bytes=EncodePaddle(output);PaddlePlan historic;
    Check(DecodePaddle(bytes,1,historic),"decode historic receipt");
    auto current=output.Claims;
    const std::array<StockPiece,1> independent{{{50,900,{},false,true}}};
    Check(UpdateClaims(current,{1,4,3,2,6,ClaimStep::Reserve,50,{0,900}},independent,true)==ClaimResult::Applied,"unrelated claim");
    ClaimRetirement proof{1,2,3,10,{0,1400},3,99,true,true,true};
    Check(UpdateClaims(current,{1,5,4,2,3,ClaimStep::Retire,10,{0,1400}},independent,true,&proof)==ClaimResult::Applied,"retire original claim");
    MaterialClaims restored;
    Check(DecodeClaims(EncodeClaims(current),1,restored)&&restored==current,"save newer ledger");
    const std::array<std::uint64_t,3> outputs{{11,12,50}};
    auto read=ReadHistoricalCraft(historic,restored,outputs,{true,true});
    Check(read==HistoricalCraftStatus::OutputsPresent,"historical receipt can be displayed");
    Check(PlanPaddle(restored,b,o,{},outputs,{true,true,true},&historic).Claims==current,"old retry preserves current ledger");
    const std::array<std::uint64_t,2> changed{{11,50}};
    Check(ReadHistoricalCraft(historic,restored,changed,{true,true})==HistoricalCraftStatus::OutputsChanged,"later use does not remint");
    Check(ReadHistoricalCraft(historic,restored,outputs,{false,true})==HistoricalCraftStatus::Denied,"not durable");
    Check(ReadHistoricalCraft(historic,restored,outputs,{true,false})==HistoricalCraftStatus::Denied,"not authorized");
    Check(ReadHistoricalCraft(historic,c,outputs,{true,true})==HistoricalCraftStatus::Conflict,"older ledger cannot validate later receipt");
    Check(ReadHistoricalCraft(historic,restored,live,{true,true})==HistoricalCraftStatus::Conflict,"source reappearance conflict");
    std::puts("PASS Artisan historical craft: retired claim, unrelated claims, durable receipt, no duplicate output or rollback");
}
