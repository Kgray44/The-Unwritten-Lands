#include "../../Source/UnwrittenLands/Quartermaster/ContainerClosure.h"
#include "../../Source/UnwrittenLands/Quartermaster/QuartermasterRecords.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    const PackLimits cap{10000,10000,{500,500,500},{500,500,500}};
    PackGraph g;g.World=42;g.Revision=1;g.Count=4;
    g.Nodes[0]={1,0,{100,100,{100,100,100}},cap,true,false,false};
    g.Nodes[1]={2,1,{100,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[2]={3,2,{100,100,{20,20,20}},cap,true,false,false};
    g.Nodes[3]={4,3,{50,50,{10,10,10}},{},false,false,false};
    ClosureOrder close{42,1,2,true,true,true,true,true};
    auto sealed=PlanClosure(g,close);
    Check(sealed.Status==PackResult::Ready&&sealed.Graph.Revision==2&&sealed.Graph.Nodes[1].Sealed,"close supported container");
    Check(EvaluateGraph(g).Gross==EvaluateGraph(sealed.Graph).Gross,"closure preserves total gross mass");
    Check(PlanClosure(sealed.Graph,close).Status==PackResult::Stale,"old request cannot overwrite current");
    auto nested=close;nested.Revision=2;nested.Container=3;
    Check(PlanClosure(sealed.Graph,nested).Status==PackResult::Sealed,"cannot access nested lock through closed crate");
    Check(MovePack(sealed.Graph,{42,2,4,1,true,true,true}).Status==PackResult::Sealed,"contents protected");
    PackGraph restored;
    Check(DecodePackGraph(EncodePackGraph(sealed.Graph),42,restored)&&restored==sealed.Graph,"closure persists in canonical pack record");
    Check(MovePack(restored,{42,2,4,1,true,true,true}).Status==PackResult::Sealed,"reloaded seal protects contents");
    auto open=close;open.Revision=2;open.Seal=false;
    open.Authorized=false;
    Check(PlanClosure(sealed.Graph,open).Status==PackResult::Denied,"cannot break somebody else's seal");
    open.Authorized=true;open.Supported=false;
    Check(PlanClosure(sealed.Graph,open).Status==PackResult::Denied,"cannot open cargo in transit");
    open.Supported=true;
    auto result=PlanClosure(sealed.Graph,open);
    Check(result.Status==PackResult::Ready&&!result.Graph.Nodes[1].Sealed&&result.Graph.Revision==3,"open authorized supported container");
    Check(MovePack(result.Graph,{42,3,4,1,true,true,true}).Status==PackResult::Ready,"contents accessible");
    auto root=close;root.Container=1;
    Check(PlanClosure(g,root).Status==PackResult::Invalid,"virtual support cannot seal");
    auto noLatch=close;noLatch.ClosureCapable=false;
    Check(PlanClosure(g,noLatch).Status==PackResult::Denied,"physical closure required");
    auto again=open;again.Revision=3;
    Check(PlanClosure(result.Graph,again).Status==PackResult::Unchanged,"same state no revision consumption");
    std::puts("PASS Quartermaster explicit closure: authorization, support, nested protection, stale operation and unchanged mass");
}
