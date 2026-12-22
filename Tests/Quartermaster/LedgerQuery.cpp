#include "../../Source/UnwrittenLands/Quartermaster/LedgerQuery.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    auto claims=NewClaims(1);
    std::array<StockPiece,5> stock{{{10,6000,{},false,true},{11,6000,{},false,true},{12,6000,{},false,true},
        {20,30000,{},false,true},{30,40000,{},true,true}}};
    Check(FindClaimableRun(claims,1,0,{stock.data(),3},18000).Choice.Status==Selection::Unavailable,"three 6m remnants cannot satisfy 18m");
    Check(UpdateClaims(claims,{1,1,0,2,3,ClaimStep::Reserve,20,{0,12000}},stock,true)==ClaimResult::Applied,"claim first 12m");
    auto q=FindClaimableRun(claims,1,1,stock,18000);
    Check(q.Choice.Status==Selection::Found && q.Choice.Piece==20 && q.Choice.Hold==Segment{12000,30000},"remaining exact 18m");
    Check(q.FreeMm==36000 && q.LongestMm==18000,"local free total separate from longest");
    const std::array<Segment,1> external{{{10000,14000}}};stock[3].Held=external;
    q=FindClaimableRun(claims,1,1,stock,18000);
    Check(q.Choice.Status==Selection::Unavailable && q.FreeMm==34000 && q.LongestMm==16000,"overlapping holds union exactly");
    Check(FindClaimableRun(claims,1,0,stock,1).Choice.Status==Selection::Invalid,"stale revision");
    Check(FindClaimableRun(claims,2,1,stock,1).Choice.Status==Selection::Invalid,"cross-world query");
    auto malformed=claims;malformed.Entries[0].Part.End=40000;
    Check(FindClaimableRun(malformed,1,1,stock,1).Choice.Status==Selection::Invalid,"invalid claim rejected");
    stock[3].LocalAndAllowed=false;
    q=FindClaimableRun(claims,1,1,stock,1);
    Check(q.FreeMm==18000 && q.LongestMm==6000,"only local permitted stock counted");
    std::puts("PASS Quartermaster LedgerQuery: exact available length, claims, external holds and privacy scope");
}
