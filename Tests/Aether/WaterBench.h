#pragma once
#include "Aether/WaterWorkshop.h"

// Explicit test installation following Ingenuity TestWaterLift geometry.
// Each part and wire must pass ordinary placement and contact validation.
inline bool fitMill(Aether::MR::Workbench& board,Aether::MR::Grant g){
    using namespace Ingenuity::Forge;
    using namespace Ingenuity::Forge::Spatial;
    board.Refresh(g);
    auto place=[&](Request request)->Id{
        auto p=board.Preview(g,board.View.Seen,request);
        return p.State.Status==Result::Preview&&board.Submit(g,p.Key).Status==Result::Committed?p.Item:0;
    };
    auto put=[&](Kind k,double x,double y,double z=142.,int teeth=20,double spin=0.){
        auto p=Make(k,teeth);p.Pos={x,y,z};p.Spin=spin;
        return place(Placement{p});
    };
    if(!put(Kind::Bearing,35,-80)||!put(Kind::Shaft,0,-80)||!put(Kind::Flywheel,-17,-80)||
       !put(Kind::Gear,0,-80,142,40)||!put(Kind::Bearing,35,-20)||!put(Kind::Shaft,0,-20)||
       !put(Kind::Gear,0,-20,142,20,Tau/40.))return false;
    const auto gen=put(Kind::Generator,-27,-20),pack=put(Kind::Battery,33,65,198);
    return gen&&pack&&place(Wire{0,gen,pack,1,0})&&place(Wire{0,pack,gen,1,0});
}
