#include "../../Source/UnwrittenLands/Quartermaster/DepositRecord.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool q,const char*m){if(!q){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    PackGraph g{1,1,6};
    const PackLimits roomy{5000,5000,{500,500,500},{500,500,500}};
    g.Nodes[0]={1,0,{100,100,{100,100,100}},roomy,true};
    g.Nodes[1]={2,0,{100,100,{100,100,100}},{500,500,{500,500,500},{500,500,500}},true};
    g.Nodes[2]={3,0,{100,100,{100,100,100}},roomy,true};
    g.Nodes[3]={11,1,{300,200,{40,40,40}}};
    g.Nodes[4]={12,1,{300,200,{40,40,40}}};
    g.Nodes[5]={13,1,{300,200,{40,40,40}}, {},false,true,false};
    const std::array<DepositItem,3> items{{{12,1,true,false},{11,1,true,false},{13,1,true,false}}};
    const std::array<DepositRoute,3> routes{{{1,2,StorePriority::Labelled,2,true,true},{1,3,StorePriority::General,1,true,true},{1,1,StorePriority::Explicit,0,true,true}}};
    auto p=PlanDeposit(g,1,1,items,routes,false);
    Check(p.Status==PackResult::Ready&&p.Moved==2&&p.Skipped==1&&p.Graph.Revision==2,"one-action partial deposit one graph revision");
    Check(p.Graph.Nodes[3].Parent==2&&p.Graph.Nodes[4].Parent==3&&p.Graph.Nodes[5].Parent==1,"label first, full rack fallback, pinned preserved");
    Check(PlanDeposit(g,1,1,items,routes,true).Graph==g,"whole request does not silently partially move");
    auto record=EncodeDeposit(p);DepositPlan restored;
    Check(DecodeDeposit(record,1,restored)&&restored.Graph==p.Graph&&restored.Source==1&&restored.Moved==2,"valid durable deposit receipt");
    auto corrupt=record;corrupt[0]^=1;
    Check(!DecodeDeposit(corrupt,1,restored)&&restored.Graph==p.Graph,"failed restore retains prior state");
    const std::array<UndoRoute,2> reverse{{{11,2,true,true},{12,3,true,true}}};
    auto undo=UndoDeposit(restored,1,p.Graph,2,reverse);
    Check(undo.Status==PackResult::Ready&&undo.Graph.Revision==3&&undo.Graph.Nodes[3].Parent==1&&undo.Graph.Nodes[4].Parent==1,"undo deposit only with fresh reverse rights");
    auto deniedUndo=reverse;deniedUndo[1].Allowed=false;
    Check(UndoDeposit(p,1,p.Graph,2,deniedUndo).Graph==p.Graph,"denied undo leaves all intact");
    Check(UndoDeposit(p,1,undo.Graph,2,reverse).Status==PackResult::Stale,"cannot undo twice");
    auto denied=routes;denied[0].Reachable=false;denied[1].Reachable=false;
    auto q=PlanDeposit(g,1,1,items,denied,false);
    Check(q.Moved==0&&q.Graph==g,"no wall or remote transfer");
    Check(PlanDeposit(p.Graph,1,1,items,routes,false).Status==PackResult::Stale,"stale revision never repeats move");
    std::puts("PASS Quartermaster automatic deposit stable priority, bounded capacity, protection and atomic revision");
}
