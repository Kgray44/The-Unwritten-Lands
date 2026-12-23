#include "../../Source/UnwrittenLands/Quartermaster/MountSwap.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits cap{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    PackGraph g{};g.World=1;g.Revision=5;g.Count=8;
    g.Nodes[0]={1,0,{1,1,{1,1,1}},cap,true,false,false}; // person
    g.Nodes[1]={2,0,{1,1,{1,1,1}},cap,true,false,false}; // stash
    g.Nodes[2]={3,1,{1,1,{1,1,1}},cap,true,false,false}; // pack mount
    g.Nodes[3]={4,1,{1,1,{1,1,1}},cap,true,false,false}; // glider mount
    g.Nodes[4]={5,3,{1000,15000,{500,350,250}},cap,true,false,false};
    g.Nodes[5]={6,5,{500,500,{100,100,100}},{},false,false,false};
    g.Nodes[6]={7,2,{3000,20000,{800,350,150}},{},false,false,false}; // folded glider
    g.Nodes[7]={8,1,{100,100,{50,50,50}},{},false,true,false}; // belt camera
    const std::array<MountSlot,2> slots{{{3,1,1},{4,1,2}}};
    MountRequest req{1,5,7,4,2,2,false,true,true};
    auto p=PlanMountSwap(g,slots,req);
    Check(p.Status==MountResult::NeedsStash&&p.Displaced==5&&p.Graph==g,"back conflict prompts stash");
    req.AllowStash=true;
    p=PlanMountSwap(g,slots,req);
    Check(p.Status==MountResult::Ready&&p.Graph.Revision==6&&p.Graph.Nodes[4].Parent==2&&
        p.Graph.Nodes[5].Parent==5&&p.Graph.Nodes[6].Parent==4&&p.Graph.Nodes[7].Parent==1,"one atomic switch keeps pack intact and camera equipped");
    req.SafeStationary=false;
    Check(PlanMountSwap(g,slots,req).Status==MountResult::Denied,"no forced in-air swap");
    auto pinned=g;pinned.Nodes[4].Pinned=true;req.SafeStationary=true;
    Check(PlanMountSwap(pinned,slots,req).Status==MountResult::Blocked,"pinned pack not displaced");
    const std::array<MountSlot,2> harness{{{3,1,1},{4,2,2}}};
    p=PlanMountSwap(g,harness,req);
    Check(p.Status==MountResult::Ready&&p.Graph.Nodes[4].Parent==3&&p.Graph.Nodes[6].Parent==4,"compatible separately qualified harness");
    std::puts("PASS Quartermaster MountSwap: physical exclusive slots, preview, consent, protected pack and compatible harness");
}
