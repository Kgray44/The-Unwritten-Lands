#include "../../Source/UnwrittenLands/Quartermaster/SupplyQueue.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const SupplyFacts facts{0,0,22,50,22,0,true,true,true};
    const SupplyIntent A{1,5,10,20,30,40,20,50,1,0};
    const SupplyIntent B{1,6,10,21,30,41,20,50,1,0};
    std::array<QueueRequest,2> q{{{A,facts,false,1,false},{B,facts,true,2,false}}};
    auto p=PlanSupplyQueue(1,30,10,q,{});
    Check(p.Valid&&p.Entries[1].Status==QueueStatus::Proposed&&p.Entries[1].Order.Amount==22&&
        p.Entries[0].Status==QueueStatus::Unavailable,"explicit project first; surplus cannot allocate twice");
    q[1].Intent.Source=20;q[1].Intent.Destination=10;q[1].ProjectPriority=false;
    p=PlanSupplyQueue(1,30,10,q,{});
    Check(p.Valid&&p.Entries[0].Status==QueueStatus::Proposed&&p.Entries[1].Status==QueueStatus::Cycle,"reverse route refused");
    const std::array<RouteEdge,2> active{{{100,20,21},{101,21,10}}};
    p=PlanSupplyQueue(1,30,10,{q.data(),1},active);
    Check(p.Valid&&p.Entries[0].Status==QueueStatus::Cycle,"multi-hop reverse route refused");
    q[1].Intent=B;q[1].RequestTick=1;q[1].Intent.Id=4;
    p=PlanSupplyQueue(1,30,10,q,{});
    Check(p.Valid&&p.Entries[1].Status==QueueStatus::Proposed,"stable ID breaks equal waiting age");
    std::puts("PASS Quartermaster SupplyQueue: priority, shared stock limits, stable order and route cycles");
}
