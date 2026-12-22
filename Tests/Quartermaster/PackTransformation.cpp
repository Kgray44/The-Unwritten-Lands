#include "../../Source/UnwrittenLands/Quartermaster/PackTransformation.h"
#include "../../Source/UnwrittenLands/Quartermaster/QuartermasterRecords.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    PackGraph g{1,1,3};
    PackLimits cap{100000,100000,{4000,1000,1000},{4000,1000,1000}};
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},cap,true};
    g.Nodes[1]={10,1,{40000,80000,{3000,300,300}}};
    g.Nodes[2]={11,1,{100,100,{50,50,50}}};
    PackTransform job{1,1,10,1,500,2,{{{20,1,{30000,60000,{3000,250,200}}},{21,1,{9500,19000,{3000,100,100}}}}}};
    TransformAccess ok{true,true,true,true};
    auto t=PlanPackTransform(g,job,ok);
    Check(t.Status==PackResult::Ready&&t.Graph.Revision==2&&t.Graph.Count==4,"material transform");
    Check(FindPack(t.Graph,10)==MaxPackNodes&&FindPack(t.Graph,20)!=MaxPackNodes,"source removed once");
    Check(EvaluateGraph(g).Gross[0]-EvaluateGraph(t.Graph).Gross[0]==500,"explicit waste conservation");
    Check(t.Graph.Nodes[FindPack(t.Graph,11)]==g.Nodes[2],"unrelated custody unchanged");
    Check(PlanPackTransform(t.Graph,job,ok).Status==PackResult::Stale,"old command cannot recreate outputs");
    PackGraph restored;
    Check(DecodePackGraph(EncodePackGraph(t.Graph),1,restored)&&restored==t.Graph,"exact persisted output custody");
    auto bad=job;bad.Outputs[1].Id=11;
    Check(PlanPackTransform(g,bad,ok).Status==PackResult::Invalid,"existing live identity rejected");
    bad=job;bad.Outputs[1].Shell.MassGrams++;
    Check(PlanPackTransform(g,bad,ok).Status==PackResult::Invalid,"material minting refused");
    bad=job;bad.Outputs[0].Shell.VolumeCm3=99000;
    Check(PlanPackTransform(g,bad,ok).Status==PackResult::Volume,"capacity still applies");
    auto sealed=g;sealed.Nodes[0].Sealed=true;
    Check(PlanPackTransform(sealed,job,ok).Status==PackResult::Sealed,"closed source refused");
    auto denied=ok;denied.MaterialReceipt=false;
    Check(PlanPackTransform(g,job,denied).Status==PackResult::Denied,"no independently owned material proposal, no mutation");
    std::puts("PASS Quartermaster atomic local material transformation: mass, custody, capacity, stale replay");
}
