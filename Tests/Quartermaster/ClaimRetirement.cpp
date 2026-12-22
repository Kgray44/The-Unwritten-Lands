#include "../../Source/UnwrittenLands/Quartermaster/MaterialClaims.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* m){if(!b){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto state=NewClaims(1);std::uint64_t seq=0;
    auto legacy=EncodeClaims(state);legacy[3]=0x31;MaterialClaims migrated;
    Check(DecodeClaims(legacy,1,migrated)&&migrated==state,"legacy QMC1 remains readable");
    for(std::uint64_t i=1;i<=80;++i){
        const auto source=1000+i,claim=2000+i;
        const std::array<StockPiece,1> stock{{{source,1000,{},false,true}}};
        Check(UpdateClaims(state,{1,++seq,state.Revision,2,claim,ClaimStep::Reserve,source,{0,1000}},stock,true)==ClaimResult::Applied,"reserve exact piece");
        Check(UpdateClaims(state,{1,++seq,state.Revision,2,claim,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage piece");
        Check(UpdateClaims(state,{1,++seq,state.Revision,2,claim,ClaimStep::Consume},stock,true)==ClaimResult::Applied,"consume once");
        ClaimOrder retire{1,++seq,state.Revision,2,claim,ClaimStep::Retire,source,{0,1000}};
        auto before=state;
        Check(UpdateClaims(state,retire,{},true)==ClaimResult::Denied&&state==before,"no unproved retirement");
        ClaimRetirement proof{1,2,claim,source,{0,1000},seq-1,999+i,true,true,true};
        Check(UpdateClaims(state,retire,stock,true,&proof)==ClaimResult::Unavailable&&state==before,"live source blocks retirement");
        Check(UpdateClaims(state,retire,{},true,&proof)==ClaimResult::Applied,"backed retired source releases finite slot");
        Check(UpdateClaims(state,retire,{},true,&proof)==ClaimResult::Replay,"exact retirement retry");
        Check(state.Entries[0]==MaterialClaim{},"no retained slot leak");
        auto bytes=EncodeClaims(state);MaterialClaims restored;
        Check(DecodeClaims(bytes,1,restored)&&restored==state,"retirement replay boundary durable");
    }
    auto old=ClaimOrder{1,1,0,2,2001,ClaimStep::Reserve,1001,{0,1000}};
    const std::array<StockPiece,1> staleStock{{{1001,1000,{},false,true}}};
    Check(UpdateClaims(state,old,staleStock,true)==ClaimResult::Stale,"old replay cannot reallocate retired source");
    Check(state.Revision==320&&ValidClaims(state),"80 operations exceed original 32 capacity without minting or leak");
    std::puts("PASS Quartermaster 80 complete material lifecycles, proven retirement, replay and reload");
}
