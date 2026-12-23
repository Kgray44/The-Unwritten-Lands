#include "../../Source/UnwrittenLands/Quartermaster/WorldRecords.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool q,const char* why){if(!q){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    PackGraph g{1,1,4};
    const PackLimits limits{100000,100000,{4000,1000,1000},{4000,1000,1000}};
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},limits,true};
    g.Nodes[1]={2,0,{1000,1000,{100,100,100}},limits,true};
    g.Nodes[2]={3,0,{1000,1000,{100,100,100}},limits,true};
    g.Nodes[3]={10,1,{40000,80000,{3000,300,300}}};
    auto j=PrepareCargo(g,42,10,2,3,true);
    Check(j.Phase==CargoPhase::Prepared&&j.Manifest.Count==1,"bare log is one physical payload");
    auto lifted=AdvanceCargo(j,g,{1,42,1,0,1,CargoStep::Lift},{true,true,true});
    Check(lifted.Status==CargoResult::Applied&&lifted.Graph.Nodes[3].Parent==2,"one rig supports actual log");
    auto record=EncodeCargoJourney(lifted.Journey,lifted.Graph);CargoJourney restored;
    Check(DecodeCargoJourney(record,lifted.Graph,restored)&&restored==lifted.Journey,"bare log trip survives record");
    auto blocked=AdvanceCargo(restored,lifted.Graph,{1,42,2,1,2,CargoStep::Land},{true,true,false});
    Check(blocked.Graph==lifted.Graph,"blocked landing retains support");
    auto done=AdvanceCargo(restored,lifted.Graph,{1,42,2,1,2,CargoStep::Land},{true,true,true});
    Check(done.Status==CargoResult::Applied&&done.Graph.Nodes[3].Parent==3,"actual log lands once");
    auto replay=AdvanceCargo(done.Journey,done.Graph,{1,42,2,1,2,CargoStep::Land},{true,true,true});
    Check(replay.Status==CargoResult::Replay&&replay.Graph==done.Graph,"no duplicated delivered log");
    g.Nodes[3].Container=true;g.Nodes[3].Limits=limits;
    Check(PrepareCargo(g,42,10,2,3,true).Phase==CargoPhase::Invalid,"open container still disallowed");
    std::puts("PASS Quartermaster intact bare object cargo with persisted support and blocked landing recovery");
}
