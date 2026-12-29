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

// Isolate the turbine before connecting a new branch to the same pack.
// The switch is open. A real lamp, never a short, sits on its return.
inline bool fitCradle(Aether::MR::Workbench& w,Aether::MR::Grant g){
    using namespace Ingenuity::Forge;
    using namespace Ingenuity::Forge::Spatial;
    if(w.C.Built.Wires||!w.C.Power.CellId)return false;
    auto candidate=std::make_unique<Workbench>();
    candidate->C=w.C;candidate->Refresh(g);
    auto place=[&](Request request)->Id{
        auto p=candidate->Preview(g,candidate->View.Seen,request);
        return p.State.Status==Result::Preview&&candidate->Submit(g,p.Key).Status==Result::Committed?p.Item:0;
    };
    auto part=[&](Kind k,double y){
        for(int i=0;i<w.C.Built.Count;++i)if(w.C.Built.Parts[i].Type==k)return w.C.Built.Parts[i].Id;
        auto p=Make(k);p.Pos={33.,y,198.};return place(Placement{p});
    };
    const auto pack=w.C.Power.CellId,knife=part(Kind::Switch,112),lamp=part(Kind::Lamp,185);
    if(!knife||!lamp||!place(Wire{0,pack,knife,0,0})||!place(Wire{0,knife,lamp,1,0})||
       !place(Wire{0,lamp,pack,1,1}))return false;
    w.C=std::move(candidate->C);w.Refresh(g);return true;
}
