#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Scenario S{150,{8,0,0},{},0,0,true};
    bool stall=false,recovered=false;double stallHeight=0,recoverHeight=0;
    auto maneuver=[](double t,Vec,Vec,Controls base){
        if(t>=12&&t<16)base.Pitch=1;
        else if(t>=16&&t<20)base.Pitch=-.5;
        return base;
    };
    const auto r=Fly(StockRig(),S,120,60,[&](const FlightPoint& F){
        if(F.Seconds>12&&F.Seconds<16&&F.Aero.Stalled){if(!stall)stallHeight=F.Position.z;stall=true;}
        if(stall&&F.Seconds>20&&!F.Aero.Stalled&&!recovered){recovered=true;recoverHeight=F.Position.z;}
    },ConstantAir{},maneuver);
    Check(r.Valid&&stall&&recovered&&recoverHeight<stallHeight,"intentional stall recovery uses altitude");
    std::printf("measured energy residual %.6f J\n",r.MaxEnergyResidualJ);
    Check(r.MaxEnergyResidualJ<.05,"maneuver no hidden energy");
    Scenario low{5,{8,0,0},{},0,0,true};
    auto delayed=[](double,Vec,Vec,Controls C){C.Pitch=1;return C;};
    const auto near=Fly(StockRig(),low,120,60,NoTrace{},ConstantAir{},delayed);
    Check(near.Valid&&near.Landed&&near.LoadedSeconds<5,"low altitude cannot invent time");
    std::printf("PASS Kestrel commanded stall and recovery, altitude loss %.3f m, max residual %.3f J\n",stallHeight-recoverHeight,r.MaxEnergyResidualJ);
}
