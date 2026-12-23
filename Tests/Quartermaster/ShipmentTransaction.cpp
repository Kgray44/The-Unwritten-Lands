#include "../../Source/UnwrittenLands/Quartermaster/ShipmentTransaction.h"
#include "../../Source/UnwrittenLands/Quartermaster/QuartermasterRecords.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    const PackLimits cap{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    PackGraph g{};g.World=1;g.Revision=1;g.Count=5;
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[1]={2,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[2]={3,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[3]={4,1,{2000,15000,{500,350,250}},cap,true,false,true};
    g.Nodes[4]={5,4,{4000,5000,{400,250,150}},{},false,false,false};
    const auto cargo=PrepareCargo(g,8,4,2,3,true);
    const SupplyIntent i{1,9,1,3,40,50,20,50,1,18};
    const SupplyFacts f{12,5,22,33,22,22,true,true,true};
    const auto supply=ReserveSupply(i,f,1,false);
    auto claims=NewClaims(1);
    const std::array<StockPiece,1> stock{{{5,22,{},false,true}}};
    Check(UpdateClaims(claims,{1,1,0,20,21,ClaimStep::Reserve,5,{0,22}},stock,true)==ClaimResult::Applied,"actual stock reserved");
    Check(UpdateClaims(claims,{1,2,1,20,21,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"actual stock staged");
    ShipmentState s{g,cargo,supply.Order,claims,{20,21,5}};
    Check(ValidShipment(s),"cross-record binding");
    const ShipmentCommand dispatch{1,1,0,1,2,ShipmentStep::Dispatch};
    auto p=AdvanceShipment(s,dispatch,{true,true,true,true});
    Check(p.Status==ShipmentResult::Applied && p.State.Cargo.Phase==CargoPhase::Suspended &&
        p.State.Supply.Phase==SupplyPhase::InTransit && p.State.Claims==claims,"dispatch atomic");
    auto lost=p.State;lost.Supply.Cargo=99;
    Check(!ValidShipment(lost),"cross-shipment tamper rejected");
    ShipmentState loaded;loaded.Bound=p.State.Bound;
    Check(DecodePackGraph(EncodePackGraph(p.State.Graph),1,loaded.Graph) &&
        DecodeCargoJourney(EncodeCargoJourney(p.State.Cargo,p.State.Graph),loaded.Graph,loaded.Cargo) &&
        DecodeSupplyOrder(EncodeSupplyOrder(p.State.Supply),1,loaded.Supply) &&
        DecodeClaims(EncodeClaims(p.State.Claims),1,loaded.Claims) && loaded==p.State && ValidShipment(loaded),"cross-record reload");
    auto blocked=AdvanceShipment(loaded,{2,2,1,2,2,ShipmentStep::Arrive},{true,true,false,true});
    Check(blocked.Status==ShipmentResult::Denied && blocked.State==p.State,"full receiver holds exact state");
    const auto a=AdvanceShipment(loaded,{2,2,1,2,2,ShipmentStep::Arrive},{true,true,true,true});
    Check(a.Status==ShipmentResult::Applied && a.State.Cargo.Phase==CargoPhase::Arrived &&
        a.State.Supply.Phase==SupplyPhase::Arrived && a.State.Graph.Nodes[3].Parent==3,"exact crate arrived");
    Check(!a.State.Claims.Entries[0].Id && ValidShipment(a.State),"release source claim in same transaction");
    Check(AdvanceShipment(a.State,{2,2,1,2,2,ShipmentStep::Arrive},{true,false,false,false}).Status==ShipmentResult::Replay,"no duplicate receipt");
    auto r=AdvanceShipment(p.State,{2,2,1,2,2,ShipmentStep::Return},{true,true,true,true});
    Check(r.Status==ShipmentResult::Applied && r.State.Cargo.Phase==CargoPhase::Returned &&
        r.State.Supply.Phase==SupplyPhase::Returned && r.State.Graph.Nodes[3].Parent==1,"cancel via safe return");
    auto cancel=AdvanceShipment(s,{1,1,0,1,2,ShipmentStep::Cancel},{true,true,true,true});
    Check(cancel.Status==ShipmentResult::Applied && cancel.State.Cargo.Phase==CargoPhase::Prepared && !cancel.State.Claims.Entries[0].Id,"cancel before lift");
    Check(s.Claims==claims && s.Graph==g,"abandoned proposal retains precommit state");
    std::puts("PASS Quartermaster ShipmentTransaction: actual exact claim + sealed custody + supply order");
}
