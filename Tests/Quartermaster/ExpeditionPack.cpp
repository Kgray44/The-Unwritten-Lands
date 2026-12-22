#include "../../Source/UnwrittenLands/Quartermaster/ExpeditionPack.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W) { if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);} }
int main()
{
    const PackLimits support{100000,100000,{3000,1000,1000},{3000,1000,1000}};
    const PackLimits small{5000,3000,{200,200,200},{200,200,200}};
    const PackLimits wide{6000,2500,{500,200,200},{500,200,200}};
    PackGraph g{};g.World=1;g.Revision=8;g.Count=6;
    g.Nodes[0]={1,0,{1,1,{1,1,1}},support,true,false,false};
    g.Nodes[1]={2,1,{100,4000,{300,300,300}},small,true,false,false};
    g.Nodes[2]={3,1,{100,4000,{500,300,300}},wide,true,false,false};
    g.Nodes[3]={4,1,{3000,2000,{150,150,150}},{},false,false,false};
    g.Nodes[4]={5,1,{2000,2000,{400,100,100}},{},false,false,false};
    g.Nodes[5]={6,1,{100,100,{50,50,50}},{},false,true,false};
    // First preference would put the dense item in the wide bay, excluding the long one.
    std::array<ExpeditionNeed,3> needs{{
        {4,true,2,{3,2},true},{5,true,1,{3},true},{6,false,1,{2},true}
    }};
    auto p=PlanExpedition(g,1,8,needs,false);
    Check(p.Status==ExpeditionStatus::Ready && p.Graph.Revision==9,"exactly one revision");
    Check(p.Graph.Nodes[3].Parent==2 && p.Graph.Nodes[4].Parent==3,"backtrack for required long item");
    Check(p.Graph.Nodes[5].Parent==1 && p.MissingOptional==1,"leave pinned camera and report optional not packed");
    needs[2].Required=true;
    auto denied=PlanExpedition(g,1,8,needs,false);
    Check(denied.Status==ExpeditionStatus::RequiredUnavailable && denied.Graph==g,"required failure atomic");
    auto partial=PlanExpedition(g,1,8,needs,true);
    Check(partial.Status==ExpeditionStatus::Partial && partial.MissingRequired==1,"explicit partial allowed");
    needs[2].Item=4;
    Check(PlanExpedition(g,1,8,needs,true).Status==ExpeditionStatus::Invalid,"duplicate requested identities rejected");
    needs[2]={99,true,1,{2},true};
    Check(PlanExpedition(g,1,8,needs,false).Status==ExpeditionStatus::RequiredUnavailable,"missing item not minted");
    Check(PlanExpedition(g,1,7,needs,false).Status==ExpeditionStatus::Stale,"stale preview rejected");
    std::puts("PASS Quartermaster ExpeditionPack: bounded swap, pins, missing roles, explicit partial");
}
