#include "../../Source/UnwrittenLands/Quartermaster/ExpeditionPreset.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits cap{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    const PackLimits small{10000,5000,{300,300,200},{300,300,200}};
    PackGraph g{};g.World=1;g.Revision=1;g.Count=6;
    g.Nodes[0]={1,0,{1,1,{1,1,1}},cap,true,false,false};
    g.Nodes[1]={2,0,{1,1,{1,1,1}},cap,true,false,false};
    g.Nodes[2]={3,1,{100,6000,{300,300,200}},small,true,false,false};
    g.Nodes[3]={4,2,{2000,1000,{500,100,100}},{},false,false,false}; // preferred tool too long
    g.Nodes[4]={5,2,{1000,1000,{100,100,100}},{},false,false,false}; // equivalent
    g.Nodes[5]={6,1,{100,100,{100,100,100}},{},false,true,false}; // belt camera
    PresetRole tool{};tool.Id=100;tool.Required=true;tool.AllowEquivalent=true;tool.Preferred=4;tool.Count=2;
    tool.Options[0]={4,false,true,1,{3}};tool.Options[1]={5,true,true,1,{3}};
    PresetRole camera{};camera.Id=101;camera.Required=true;camera.Preferred=6;camera.Count=1;
    camera.Options[0]={6,false,true,1,{1}};
    PresetRole optional{};optional.Id=102;optional.Required=false;
    std::array<PresetRole,3> roles{{tool,camera,optional}};
    auto p=PlanPreset(g,1,1,roles,false);
    Check(p.Status==PresetStatus::Ready&&p.MissingOptional==1&&p.Choices[0]==5&&p.Choices[1]==6,
        "approved equivalent when preferred doesn't fit; belt camera kept");
    Check(p.Graph.Nodes[4].Parent==3&&p.Graph.Nodes[5].Parent==1,"one batch pack");
    roles[0].AllowEquivalent=false;
    p=PlanPreset(g,1,1,roles,false);
    Check(p.Status==PresetStatus::RequiredUnavailable&&p.Graph==g,"no implicit substitute");
    roles[0].AllowEquivalent=true;roles[2].Required=true;
    p=PlanPreset(g,1,1,roles,true);
    Check(p.Status==PresetStatus::Partial&&p.MissingRequired==1,"explicit available-only plan");
    std::puts("PASS Quartermaster ExpeditionPreset: approved alternatives, required roles, optional miss, no minted stock");
}
