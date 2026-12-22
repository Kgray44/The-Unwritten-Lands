#include "../../Source/UnwrittenLands/Quartermaster/QuartermasterRecords.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits cap{10000,10000,{500,500,500},{500,500,500}};
    PackGraph g{};g.World=7;g.Revision=2;g.Count=4;
    g.Nodes[0]={1,0,{1,1,{1,1,1}},cap,true,false,false};
    g.Nodes[1]={2,0,{1,1,{1,1,1}},cap,true,false,false};
    g.Nodes[2]={3,0,{1,1,{1,1,1}},cap,true,false,false};
    g.Nodes[3]={4,1,{500,2000,{300,200,100}},cap,true,false,true};
    auto j=PrepareCargo(g,12,4,2,3,true);
    auto moved=AdvanceCargo(j,g,{7,12,1,0,2,CargoStep::Lift},{true,true,true});
    auto graphBytes=EncodePackGraph(moved.Graph);
    PackGraph loaded;
    Check(DecodePackGraph(graphBytes,7,loaded) && loaded==moved.Graph,"pack graph roundtrip");
    Check(!DecodePackGraph(graphBytes,8,loaded),"wrong world");
    auto broken=graphBytes;broken.back()=1;
    Check(!DecodePackGraph(broken,7,loaded) && loaded==moved.Graph,"noncanonical padding rejected");
    const auto cargoBytes=EncodeCargoJourney(moved.Journey,moved.Graph);
    CargoJourney recovered;
    Check(DecodeCargoJourney(cargoBytes,loaded,recovered) && recovered==moved.Journey,"suspended journey roundtrip");
    Check(!DecodeCargoJourney(cargoBytes,g,recovered),"cargo record mismatched support rejected");
    const auto land=AdvanceCargo(recovered,loaded,{7,12,2,1,3,CargoStep::Land},{true,true,true});
    Check(land.Status==CargoResult::Applied,"resume suspended journey");
    const SupplyIntent I{7,20,1,3,99,6,20,50,1,18};
    const SupplyFacts F{12,5,22,33,22,18,true,true,true};
    auto order=ReserveSupply(I,F,2,false);
    const auto s=AdvanceSupply(order.Order,{7,20,1,1,SupplyStep::Dispatch,12},{true,true,true,true});
    auto supplyBytes=EncodeSupplyOrder(s.Order);SupplyOrder restored;
    Check(DecodeSupplyOrder(supplyBytes,7,restored) && restored==s.Order,"in-transit order roundtrip");
    Check(!DecodeSupplyOrder(supplyBytes,8,restored),"cross-world order refused");
    supplyBytes[0]=0;
    Check(!DecodeSupplyOrder(supplyBytes,7,restored)&&restored==s.Order,"corrupt header refused");
    auto arrived=AdvanceSupply(restored,{7,20,2,2,SupplyStep::Arrive,12},{true,true,true,true});
    Check(arrived.Status==SupplyResult::Applied,"resume order");
    std::uint32_t rng=1729;
    for (unsigned i=0;i<1000;++i) {
        rng=rng*1664525u+1013904223u;
        auto trial=graphBytes;
        trial[rng%trial.size()]^=static_cast<std::uint8_t>(1u<<(rng%8));
        auto dest=loaded;
        if(DecodePackGraph(trial,7,dest)) Check(EncodePackGraph(dest)==trial,"accepted graph must be canonical");
        else Check(dest==loaded,"failed decode must preserve destination");
    }
    std::puts("PASS Quartermaster records: world-bound graph, cargo and supply restore and resumed progression");
}
