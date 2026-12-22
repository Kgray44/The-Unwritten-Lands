#include "../../Source/UnwrittenLands/Quartermaster/SettlementLedger.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    std::array<StockView,7> stock{{
        {11,1,20,1,52,StockUnit::Count,StockState::Free,1,true,true,false},
        {12,1,20,1,32,StockUnit::Count,StockState::Reserved,1,true,true,false},
        {13,1,30,1,8,StockUnit::Count,StockState::InTransit,1,true,false,false},
        {14,1,20,1,1,StockUnit::Count,StockState::Installed,1,true,true,false},
        {15,1,99,1,1000,StockUnit::Count,StockState::Free,1,false,true,false},
        {16,1,40,1,6,StockUnit::Count,StockState::Free,1,true,false,false},
        {17,2,20,1,200,StockUnit::Millimetre,StockState::Free,1,true,true,false}
    }};
    auto L=SummarizeStock(1,1,1,StockUnit::Count,stock);
    Check(L.Valid&&L.Here==84&&L.Reserved==32&&L.Free==52&&L.InTransit==8&&L.Installed==1&&L.RemoteObserved==6,"separate quantities and private exclusion");
    L=SummarizeStock(1,1,2,StockUnit::Millimetre,stock);
    Check(L.Valid&&L.Free==200,"units remain explicit");
    auto stale=stock;stale[0].Revision=2;
    Check(!SummarizeStock(1,1,1,StockUnit::Count,stale).Valid,"mixed visible revisions invalid");
    auto duplicate=stock;duplicate[1].Id=duplicate[0].Id;
    Check(!SummarizeStock(1,1,1,StockUnit::Count,duplicate).Valid,"duplicate item never double counts");
    stock[0].Protected=true;
    L=SummarizeStock(1,1,1,StockUnit::Count,stock);
    Check(L.Valid&&L.Free==0&&L.Protected==52&&L.Here==84,"protected remains counted, never available");
    std::puts("PASS Quartermaster settlement ledger: local, reserved, installed, transit, remote and protected quantities");
}
