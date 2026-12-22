#include "../../Source/UnwrittenLands/Quartermaster/CargoBalance.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits cap{100000,100000,{2000,1000,1000},{2000,1000,1000}};
    PackGraph g{};g.World=1;g.Revision=4;g.Count=3;
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[1]={2,1,{10000,10000,{500,350,250}},cap,true,false,true};
    g.Nodes[2]={3,2,{30000,1000,{100,100,100}},{},false,false,false};
    const BodyMass base{200,{0,0,0},{5,10,12}};
    std::array<CargoPose,1> poses{{{2,5,{1000,0,200},{1,1,1}}}};
    auto fore=AssessCargo(g,1,base,poses);
    Check(fore.Valid&&fore.MassKg==240&&std::abs(fore.CenterM[0]-1./6)<1e-12,"40kg nested unit counted once");
    Check(std::abs(fore.MomentNm[1]-392.4)<1e-9,"forward moment");
    poses[0].CenterMm[0]=-1000;
    auto aft=AssessCargo(g,1,base,poses);
    Check(aft.Valid&&std::abs(aft.CenterM[0]+1./6)<1e-12&&aft.MomentNm[1]<0,"mirrored moment");
    const std::array<CargoPlacement,2> options{{{2,6,{0,0,200},true},{2,7,{0,0,100},false}}};
    auto plan=BalanceCargo(g,1,base,poses,options,1,4,true);
    Check(plan.Status==BalanceResult::Proposed&&plan.Pose.Slot==6&&plan.After.CenterM[0]==0,"valid centered choice");
    auto pinned=g;pinned.Nodes[1].Pinned=true;
    Check(BalanceCargo(pinned,1,base,poses,options,1,4,true).Status==BalanceResult::NoImprovement,"pinned crate not moved");
    Check(BalanceCargo(g,1,base,poses,options,1,3,true).Status==BalanceResult::Stale,"stale snapshot");
    Check(!AssessCargo(g,1,base,{}).Valid,"missing actual cargo layout rejected");
    Check(!AssessCargo(g,1,base,std::array<CargoPose,1>{{{3,5,{0,0,0},{1,1,1}}}}).Valid,"descendant cannot be counted again");
    std::puts("PASS Quartermaster CargoBalance: gross mass, body moments, qualified and pinned stowage");
}
