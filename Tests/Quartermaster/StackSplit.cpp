#include "../../Source/UnwrittenLands/Quartermaster/StackSplit.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    PackLimits cap{100000,100000,{1000,1000,1000},{1000,1000,1000}};
    PackGraph g{1,1,2};g.Nodes[0]={1,0,{100,100,{30,30,30}},cap,true};g.Nodes[1]={10,1,{1001,1000,{100,100,100}}};
    StockView s{10,50,1,1,10,StockUnit::Count,StockState::Free,7,true,true,false};
    StackSplitOrder r{1,1,7,10,50,StockUnit::Count,3,{11,1,{300,300,{100,100,30}}},{12,1,{701,700,{100,100,70}}}};
    auto p=SplitStack(g,s,r,true,true);
    Check(p.Status==PackResult::Ready&&p.Portion.Quantity==3&&p.Remainder.Quantity==7&&p.Portion.Revision==8,"exact count split");
    Check(EvaluateGraph(g).Gross[0]==EvaluateGraph(p.Graph).Gross[0],"remainder retains rounding grams");
    Check(FindPack(p.Graph,10)==MaxPackNodes,"one source not duplicated");
    Check(SplitStack(p.Graph,s,r,true,true).Status==PackResult::Stale,"old request cannot reissue");
    auto remote=s;remote.LocalReachable=false;
    Check(SplitStack(g,remote,r,true,true).Status==PackResult::Denied,"remote stock observational only");
    auto reserved=s;reserved.State=StockState::Reserved;
    Check(SplitStack(g,reserved,r,true,true).Status==PackResult::Denied,"reservation not split");
    auto wrong=r;wrong.Amount=4;
    Check(SplitStack(g,s,wrong,true,true).Status==PackResult::Invalid,"mass must agree with count");
    wrong=r;wrong.Unit=StockUnit::Millimetre;
    Check(SplitStack(g,s,wrong,true,true).Status==PackResult::Invalid,"length stock cannot be reduced to generic stack");
    std::puts("PASS Quartermaster counted bulk stock split preserves units, mass and exact custody");
}
