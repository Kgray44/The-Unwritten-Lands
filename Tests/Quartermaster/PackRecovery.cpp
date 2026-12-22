#include "../../Source/UnwrittenLands/Quartermaster/PackRecovery.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits cap{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    const PackLimits tiny{1,1,{100,100,100},{100,100,100}};
    PackGraph g{};g.World=1;g.Revision=1;g.Count=5;
    g.Nodes[0]={1,0,{1,1,{1,1,1}},cap,true,false,false}; // last committed support
    g.Nodes[1]={2,0,{1,1,{1,1,1}},tiny,true,false,false}; // too small
    g.Nodes[2]={3,0,{1,1,{1,1,1}},cap,true,false,false}; // safe local support
    g.Nodes[3]={4,1,{1000,15000,{500,350,250}},cap,true,false,true};
    g.Nodes[4]={5,4,{500,500,{100,100,100}},{},false,false,false};
    const std::array<RecoverySupport,3> options{{{2,9,1000,true},{3,9,2000,true},{99,10,10,true}}};
    RecoveryRequest r{1,1,4,1,9,3000,false,true};
    Check(RecoverPack(g,r,options).Status==RecoveryResult::NotNeeded,"valid pack not teleported");
    r.ConfirmedInvalidPose=true;
    auto p=RecoverPack(g,r,options);
    Check(p.Status==RecoveryResult::Proposed&&p.Support==3&&p.Graph.Nodes[3].Parent==3&&p.Graph.Nodes[4].Parent==4,
        "closest valid support, same complete manifest");
    r.MaxDistanceMm=1500;
    Check(RecoverPack(g,r,options).Status==RecoveryResult::NoSafeSupport,"outside radius cannot recover");
    r.MaxDistanceMm=3000;r.Authorized=false;
    Check(RecoverPack(g,r,options).Status==RecoveryResult::Denied,"no unauthorized recovery");
    std::puts("PASS Quartermaster PackRecovery: no valid-pose teleport, nearest local supported recovery");
}
