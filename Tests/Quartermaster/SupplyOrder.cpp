#include "../../Source/UnwrittenLands/Quartermaster/SupplyOrder.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const SupplyIntent intent{1,9,10,20,30,40,20,50,1,18};
    const SupplyFacts facts{12,5,22,33,22,18,true,true,true};
    auto p=ReserveSupply(intent,facts,5,false);
    Check(p.Status==SupplyResult::Applied && p.Order.Amount==22 && p.Order.Remaining==11,"17 projected, 22 allocated, 11 remains");
    Check(p.Order.Phase==SupplyPhase::Reserved && ValidSupply(p.Order),"durable reserved order");
    auto repeat=ReserveSupply(intent,facts,5,false,&p.Order);
    Check(repeat.Status==SupplyResult::Replay && repeat.Order==p.Order,"no duplicate reservation");
    auto different=intent;different.Target=60;
    Check(ReserveSupply(different,facts,5,false,&p.Order).Status==SupplyResult::Conflict,"conflicting retry");
    auto blocked=facts;blocked.LongestContinuous=17;
    Check(ReserveSupply(intent,blocked,5,false).Status==SupplyResult::Unavailable,"continuous minimum checked");
    blocked=facts;blocked.ReceiverSpace=0;
    Check(ReserveSupply(intent,blocked,5,false).Status==SupplyResult::Unavailable,"full receiver");
    different=intent;different.Source=different.Destination;
    Check(ReserveSupply(different,facts,5,false).Status==SupplyResult::Invalid,"self route blocked");
    auto onroute=AdvanceSupply(p.Order,{1,9,1,1,SupplyStep::Dispatch,80},{true,true,true,true});
    Check(onroute.Status==SupplyResult::Applied && onroute.Order.Phase==SupplyPhase::InTransit,"dispatch moves claim to cargo");
    auto unsafe=AdvanceSupply(onroute.Order,{1,9,2,2,SupplyStep::Cancel,80},{true,true,true,true});
    Check(unsafe.Status==SupplyResult::Blocked && unsafe.Order==onroute.Order,"never delete cargo during cancel");
    auto hold=AdvanceSupply(onroute.Order,{1,9,2,2,SupplyStep::Arrive,80},{true,true,false,true});
    Check(hold.Status==SupplyResult::Blocked && hold.Order==onroute.Order,"hold at blocked receiver");
    auto arrived=AdvanceSupply(onroute.Order,{1,9,2,2,SupplyStep::Arrive,80},{true,true,true,true});
    Check(arrived.Status==SupplyResult::Applied && arrived.Order.Phase==SupplyPhase::Arrived && ValidSupply(arrived.Order),"arrival receipt");
    Check(AdvanceSupply(arrived.Order,{1,9,2,2,SupplyStep::Arrive,80},{true,true,true,true}).Status==SupplyResult::Replay,"arrival exact replay");
    auto cancelled=AdvanceSupply(p.Order,{1,9,1,1,SupplyStep::Cancel,0},{true,true,true,true});
    Check(cancelled.Status==SupplyResult::Applied && cancelled.Order.Phase==SupplyPhase::Cancelled,"pre-dispatch cancel releases holds");
    auto rest=facts;rest.Free=25;rest.Inbound=0;
    Check(ReserveSupply(intent,rest,6,false).Status==SupplyResult::Unavailable,"closed demand above low not reopened");
    Check(ReserveSupply(intent,rest,6,true).Status==SupplyResult::Applied,"open demand can continue above low threshold");
    std::puts("PASS Quartermaster SupplyOrder: bounded allocation, idempotent route lifecycle and cancellation");
}
