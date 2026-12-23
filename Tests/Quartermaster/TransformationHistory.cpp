#include "../../Source/UnwrittenLands/Quartermaster/TransformationHistory.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    PackGraph g{1,1,2};
    const PackLimits cap{100000,100000,{4000,1000,1000},{4000,1000,1000}};
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},cap,true};
    g.Nodes[1]={10,1,{40000,80000,{3000,300,300}}};
    PackTransform cut{1,1,10,1,500,2,{{{20,1,{30000,60000,{3000,250,200}}},{21,1,{9500,19000,{3000,100,100}}}}}};
    auto next=PlanPackTransform(g,cut,{true,true,true,true});
    Check(next.Status==PackResult::Ready,"actual split");
    ItemHistory log{1,1000,10,1,1,3000,4000,9,HistoryKind::Gathered};
    const std::array<OutputHistorySpec,2> outputs{{{20,1001,2,{KnownLength,0,3000,0,0}},{21,1002,3,{}}}};
    TransformationHistoryOrder event{1,500,2,5000,9};
    auto lineage=BindTransformationHistory(g,next.Graph,cut,log,event,outputs,true,true);
    Check(lineage.Ready&&lineage.Count==2&&lineage.Events[0].Parents[0]==ItemRef{10,1000}&&lineage.Events[1].Parents[0]==ItemRef{10,1000},"both real output identities trace to original log");
    Check(lineage.Events[0].Facts.MassGrams==30000&&lineage.Events[1].Facts.MassGrams==9500&&lineage.Events[0].Context==500,"mass and recipe bound to actual graph");
    auto tampered=next.Graph;tampered.Nodes[1].Shell.MassGrams++;
    Check(!BindTransformationHistory(g,tampered,cut,log,event,outputs,true,true).Ready,"mismatched graph rejected");
    auto bad=outputs;bad[1].History=bad[0].History;
    Check(!BindTransformationHistory(g,next.Graph,cut,log,event,bad,true,true).Ready,"unique output history required");
    std::size_t reads=0;
    auto lookup=[&](std::uint64_t World,ItemRef Ref){++reads;
        return World==1&&Ref==ItemRef{10,1000}?ResolvedHistory{HistoryStatus::Complete,log}:ResolvedHistory{};};
    auto resolved=TraceHistoryResolved(lineage.Events[0],lookup,true,2);
    Check(resolved.Status==HistoryStatus::Complete&&reads==1&&resolved.Events.size()==2&&resolved.Events[0].NaturalSource==4000,"exact indexed resolver fetches only one ancestor");
    Check(TraceHistoryResolved(lineage.Events[0],lookup,true,1).Status==HistoryStatus::Limit,"budget explicit");
    Check(TraceHistoryResolved(lineage.Events[0],[](auto,auto){return ResolvedHistory{HistoryStatus::Denied,{}};},true).Status==HistoryStatus::Denied,"archive denies access without exposing records");
    std::puts("PASS Quartermaster destructive transformation lineage and bounded history resolver");
}
