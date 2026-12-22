#include "../../Source/UnwrittenLands/Quartermaster/CargoJourney.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits ample{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    const PackLimits crate{20000,10000,{500,300,200},{500,300,200}};
    PackGraph g{};g.World=1;g.Revision=1;g.Count=5;
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},ample,true,false,false};
    g.Nodes[1]={2,0,{1000,1000,{100,100,100}},ample,true,false,false};
    g.Nodes[2]={3,0,{1000,1000,{100,100,100}},ample,true,false,false};
    g.Nodes[3]={4,1,{2000,15000,{500,350,250}},crate,true,false,true};
    g.Nodes[4]={5,4,{4000,5000,{400,250,150}},{},false,false,false};
    auto j=PrepareCargo(g,8,4,2,3,true);
    Check(j.Phase==CargoPhase::Prepared && ValidCargo(j,g),"prepared keeps source");
    CargoOrder lift{1,8,1,0,1,CargoStep::Lift};
    auto p=AdvanceCargo(j,g,lift,{true,true,true});
    Check(p.Status==CargoResult::Applied && p.Journey.Phase==CargoPhase::Suspended && p.Graph.Nodes[3].Parent==2,"one hook custody");
    Check(p.Graph.Nodes[4].Parent==4 && g.Nodes[3].Parent==1,"contents unchanged; proposal only");
    Check(ValidCargo(p.Journey,p.Graph),"save snapshot match");
    CargoOrder land{1,8,2,1,2,CargoStep::Land};
    auto denied=AdvanceCargo(p.Journey,p.Graph,land,{true,true,false});
    Check(denied.Status==CargoResult::Denied && denied.Graph==p.Graph && denied.Journey==p.Journey,"blocked landing retains hook");
    auto tampered=p.Graph;tampered.Nodes[4].Shell.MassGrams=3999;
    Check(!ValidCargo(p.Journey,tampered),"changed manifest refused");
    auto done=AdvanceCargo(p.Journey,p.Graph,land,{true,true,true});
    Check(done.Status==CargoResult::Applied && done.Graph.Nodes[3].Parent==3 && done.Journey.Phase==CargoPhase::Arrived,"secure destination");
    auto replay=AdvanceCargo(done.Journey,done.Graph,land,{true,true,true});
    Check(replay.Status==CargoResult::Replay && replay.Graph==done.Graph,"retry does not transfer twice");
    auto returned=AdvanceCargo(p.Journey,p.Graph,{1,8,2,1,2,CargoStep::Return},{true,true,true});
    Check(returned.Status==CargoResult::Applied && returned.Graph.Nodes[3].Parent==1 && returned.Journey.Phase==CargoPhase::Returned,"safe return");
    std::puts("PASS Quartermaster CargoJourney: intact sealed payload, single support, blocked landing, replay and return");
}
