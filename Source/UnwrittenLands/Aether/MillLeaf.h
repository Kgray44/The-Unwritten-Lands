#pragma once
#include "FirstLight.h"
#include <sstream>

namespace Aether {
// Only write observed events into the public part of this local page.
// Live permission, current location and private notes never enter a leaf export.
inline std::string millLeaf(const Session& s){
    if(!s.host||!s.awake||!s.sketch||!s.works.installed)return {};
    const auto& spar=s.works.spar;
    const auto at=s.stock.parent(s.stock.core.item);
    std::ostringstream out;
    out<<"The miller's thread\n";
    if(spar.courier){
        out<<"Home  ";
        for(int i=0;i<4;++i){
            const int leg=spar.remaining?3-spar.remaining:0;
            const bool here=(spar.far?3-leg:leg)==i;
            out<<(here?(spar.carryingCore()?"[◆]":spar.loaded?"[■]":"[ ]"):"───");
        }
        out<<"  Brass seat\n";
    }
    if(!spar.courier){
        out<<"A straight branch can carry the crystal. Leave a clear span beside the wheel.";
    }else if(spar.loaded)out<<"Unload the parcel before moving a crystal.";
    else if(spar.remaining)out<<"Touchdown in "<<spar.remaining<<" s. Catch spar stops it at its last berth.";
    else if(spar.carryingCore()){
        if(spar.atDestination())out<<(spar.far?"Dock core in the brass regulator.":"Dock core to your pack, then seat it.");
        else out<<"Cross span or lower core here. Keep the tips clear.";
    }else if(at==48){
        if(s.works.jam)out<<"Release the jam before charging.";
        else if(s.works.signal)out<<"Wait one second for the regulator to settle.";
        else if(s.site.dc.cell.StoredJ>=10&&s.stock.core.joules<=592)out<<"Charge dock · 10 J from the cell gives 8 J to the crystal.";
        else out<<(s.stock.core.joules>592?"Full for this charger. Sling core for the journey back.":
            "Run stream and wait one second, or crank by hand. Sling core to return.");
    }else if(spar.far)out<<"Bring the empty courier home with cross span.";
    else if(at==9&&s.works.buffer<22)out<<"Seat core and feed the station before sending it away.";
    else if(at==9)out<<"Sling core to send it to the mill, or seat core for walking.";
    else if(s.works.buffer<22)out<<"Feed the wheel station. Allow 22 J for both crossings.";
    else out<<"Stow the staff and detach core. Two crossings take 6 s and 22 J.";
    if(spar.member())out<<"\nBranch #"<<spar.member()<<" · "<<(spar.far?"mill":"home")<<" · "<<s.works.buffer<<" J left";
    if(s.stock.sources[0].event.History)out<<" · crystal #41 "<<s.stock.core.joules<<" J";
    int charged=0,landings=0,catches=0;
    for(const auto& entry:s.log){
        charged+=entry.command=="charge dock";
        landings+=entry.command=="dock core";
        catches+=entry.command=="catch spar";
    }
    if(charged||landings||catches)
        out<<"\nObserved · "<<landings<<(landings==1?" crystal landing":" crystal landings")
           <<" · "<<catches<<(catches==1?" catch":" catches")<<" · "<<charged*8<<" J delivered · "<<charged*2<<" J charger heat";
    if(landings>=2&&at==900&&!spar.member()&&!s.bound)
        out<<"\nBack at the bend · equip, light, aim, cast, steer and bind. The lantern takes its own reserve.";
    return out.str();
}
}
