#include "../../Source/UnwrittenLands/Quartermaster/WorldRecords.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    MoistureState wood{7,50,0,0,10000,500000,{},0};
    auto plan=AdvanceMoisture(wood,{7,50,0,0,3600,120000,3600,80000,900,100,180000,true},true);
    auto bytes=EncodeMoisture(plan.State);
    MoistureState restored{};
    Check(DecodeMoisture(bytes,7,50,restored)&&restored==plan.State,"powered drying receipt restored");
    Check(!DecodeMoisture(bytes,7,51,restored)&&restored==plan.State,"wrong item");
    Check(AdvanceMoisture(restored,restored.Last,true).Status==MoistureResult::Replay,"no repeated energy debit after reload");
    auto bad=bytes;bad.back()^=0x80;
    Check(!DecodeMoisture(bad,7,50,restored),"corrupt receipt no overwrite");
    const PackLimits cap{50000,100000,{2000,1000,1000},{2000,1000,1000}};
    PackGraph g{};g.World=7;g.Revision=1;g.Count=5;
    g.Nodes[0]={1,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[1]={2,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[2]={3,0,{1000,1000,{100,100,100}},cap,true,false,false};
    g.Nodes[3]={4,1,{2000,15000,{500,350,250}},cap,true,false,true};
    g.Nodes[4]={5,4,{4000,5000,{400,250,150}},{},false,false,false};
    auto c=NewClaims(7);
    const std::array<StockPiece,1> stock{{{5,22,{},false,true}}};
    Check(UpdateClaims(c,{7,1,0,20,21,ClaimStep::Reserve,5,{0,22}},stock,true)==ClaimResult::Applied,"reserve");
    Check(UpdateClaims(c,{7,2,1,20,21,ClaimStep::Stage},stock,true)==ClaimResult::Applied,"stage");
    ShipmentState s{g,PrepareCargo(g,8,4,2,3,true),
        ReserveSupply({7,9,1,3,40,50,20,50,1,18},{12,5,22,33,22,22,true,true,true},1,false).Order,
        c,{20,21,5}};
    auto lifted=AdvanceShipment(s,{1,1,0,1,2,ShipmentStep::Dispatch},{true,true,true,true});
    auto shipment=EncodeShipment(lifted.State); ShipmentState r;
    Check(DecodeShipment(shipment,7,r)&&r==lifted.State,"single complete shipment record");
    auto arrival=AdvanceShipment(r,{2,2,1,2,2,ShipmentStep::Arrive},{true,true,true,true});
    Check(arrival.Status==ShipmentResult::Applied,"restore to arrival");
    const auto arrived=EncodeShipment(arrival.State);
    Check(DecodeShipment(arrived,7,r)&&r==arrival.State,"terminal receipt restored");
    Check(AdvanceShipment(r,{2,2,1,2,2,ShipmentStep::Arrive},{true,false,false,false}).Status==ShipmentResult::Replay,"terminal replay no hold");
    shipment[4]^=1;
    Check(!DecodeShipment(shipment,7,r)&&r==arrival.State,"wrong binding rejected without mutation");
    std::puts("PASS Quartermaster WorldRecords: complete shipment and moisture receipt restoration");
}
