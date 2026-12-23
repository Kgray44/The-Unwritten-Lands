#include "../../Source/UnwrittenLands/Quartermaster/MaterialClaims.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool ok,const char* reason) { if (!ok) { std::fprintf(stderr,"%s\n",reason); std::exit(1); } }
int main()
{
    constexpr std::uint64_t World=11;
    auto s=NewClaims(World);
    const StockPiece source[]={{17,20000,{},false,true}};
    const ClaimOrder place{World,1,0,44,100,ClaimStep::Reserve,17,{0,12000}};
    auto cmd=[&](ClaimOrder order,bool authorized=true){return UpdateClaims(s,order,source,authorized);};
    Check(cmd(place,false)==ClaimResult::Denied && s.Revision==0,"denied write leaves state");
    Check(cmd(place)==ClaimResult::Applied && s.Revision==1,"reserve exact segment");
    Check(cmd(place)==ClaimResult::Replay && s.Revision==1,"same attempt retains one allocation");
    auto changed=place; changed.Part.End=10000;
    Check(cmd(changed)==ClaimResult::Conflict,"receipt binds the whole request");
    ClaimOrder wrong{12,2,1,44,100,ClaimStep::Stage};
    Check(cmd(wrong)==ClaimResult::Denied,"other world cannot stage");
    ClaimOrder rival{World,2,1,45,101,ClaimStep::Reserve,17,{8000,20000}};
    Check(cmd(rival)==ClaimResult::Unavailable,"overlapping hold rejected");
    ClaimOrder replace{World,2,1,45,100,ClaimStep::Release};
    Check(cmd(replace)==ClaimResult::Denied,"other project cannot release");
    ClaimOrder stage{World,2,1,44,100,ClaimStep::Stage};
    Check(cmd(stage)==ClaimResult::Applied && s.Entries[0].Status==ClaimStatus::Staged,"stage retains same allocation");
    const auto bytes=EncodeClaims(s);
    auto restored=NewClaims(World);
    Check(DecodeClaims(bytes,World,restored) && restored==s,"reload same staged hold and receipt");
    Check(!DecodeClaims(bytes,12,restored) && restored==s,"wrong world cannot replace state");
    auto corrupt=bytes; corrupt[0]=0;
    Check(!DecodeClaims(corrupt,World,restored) && restored==s,"invalid record is non-destructive");
    Check(UpdateClaims(restored,stage,source,true)==ClaimResult::Replay,"stage retry after reload");
    ClaimOrder done{World,3,2,44,100,ClaimStep::Consume};
    Check(UpdateClaims(restored,done,source,true)==ClaimResult::Applied,"consume staged claim");
    ClaimOrder release{World,4,3,44,100,ClaimStep::Release};
    Check(UpdateClaims(restored,release,source,true)==ClaimResult::Unavailable,"cannot resurrect consumed material");
    rival.Sequence=4; rival.Revision=3;
    Check(UpdateClaims(restored,rival,source,true)==ClaimResult::Unavailable,"consumed interval remains unavailable");
    auto stale=release; stale.Revision=2;
    Check(UpdateClaims(restored,stale,source,true)==ClaimResult::Stale,"stale revision cannot mutate");
    ClaimOrder fresh{World,4,3,45,101,ClaimStep::Reserve,17,{12000,20000}};
    Check(UpdateClaims(restored,fresh,source,true)==ClaimResult::Applied,"adjacent non-overlapping range allowed");
    Check(UpdateClaims(restored,{World,5,4,45,101,ClaimStep::Release},source,true)==ClaimResult::Applied,"release reservation");
    Check(UpdateClaims(restored,{World,6,5,45,102,ClaimStep::Reserve,17,{12000,20000}},source,true)==ClaimResult::Applied,"released range may be reallocated");
    auto overlapping=restored;
    overlapping.Entries[0].Part.End=13000;
    Check(!DecodeClaims(EncodeClaims(overlapping),World,restored),"snapshot with overlapping claims rejected");
    const auto malformed=overlapping;
    Check(UpdateClaims(overlapping,{World,7,6,45,102,ClaimStep::Release},source,true)==ClaimResult::Invalid && overlapping==malformed,"invalid claims cannot mutate");
    auto bounded=NewClaims(World);
    for (std::uint64_t i=0;i<MaterialClaims::Capacity;++i)
        Check(UpdateClaims(bounded,{World,i+1,i,45,100+i,ClaimStep::Reserve,17,
            {static_cast<std::int64_t>(i),static_cast<std::int64_t>(i+1)}},source,true)==ClaimResult::Applied,
            "fit each of 32 entries");
    Check(UpdateClaims(bounded,{World,33,32,45,132,ClaimStep::Reserve,17,{32,33}},source,true)==ClaimResult::Unavailable
        && bounded.Revision==32,"full ledger does not overwrite existing claims");
    Check(UpdateClaims(bounded,{World,33,32,45,100,ClaimStep::Release},source,true)==ClaimResult::Applied,
        "released entry frees one slot");
    Check(UpdateClaims(bounded,{World,34,33,45,132,ClaimStep::Reserve,17,{32,33}},source,true)==ClaimResult::Applied,
        "reuse slot, not claim identity");
    std::puts("PASS Quartermaster MaterialClaims: world, projects, exact ranges, bounded replay and reload");
}
