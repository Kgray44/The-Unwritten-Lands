#pragma once
#include "FirstLight.h"

namespace Aether {
// Connections and crew generation are live owner data, never save data.
// A changing roster always removes thrust. There is no shared-control
// protocol on the current standalone bank.
struct Pilot {
    Id world=0,craft=0,connection=0,crewRevision=0;
    int occupants=0;
    bool attached=false,clear=false;
    bool operator==(const Pilot&)const=default;
};
struct SternDrive {
    Pilot seat{};
    Id staff=0,rule=0,last=0,processed=0;
    double remaining=0;
    bool pressing=false;
    void reset(){*this={};}
    bool valid(const Session& s,Pilot p)const{
        return p.world==s.stock.graph.World&&p.craft&&p.connection&&p.crewRevision&&p.occupants==1&&
            p.attached&&p.clear&&s.jetEnabled&&s.host&&s.awake&&s.alteration&&s.peak>=15&&
            !s.equipped&&s.stock.parent(900)==9&&s.stock.complete(s.shaft)&&
            !s.winding.fault()&&s.safeRules();
    }
    bool control(const Session& s,Pilot p,Id now,bool held){
        if(!valid(s,p)){reset();return false;}
        if(!held){
            reset();seat=p;last=now;staff=s.stock.core.revision;rule=s.revision;return true;
        }
        if(seat!=p||staff!=s.stock.core.revision||rule!=s.revision||now<last||now-last>250){
            reset();return false;
        }
        pressing=true;last=now;return true;
    }
    // Called once by the hull owner for an accepted simulation interval.
    // Return only paid seconds. Never bill missed time or restore a lease.
    double supply(Session& s,Pilot p,Id step,double seconds,bool water){
        if(step<=processed)return 0;
        if(!pressing||!water||!valid(s,p)||seat!=p||step<last||step-last>250||
           staff!=s.stock.core.revision||rule!=s.revision||!(seconds>0&&seconds<=.25)){
            reset();return 0;
        }
        if(remaining<1.e-9){
            if(!s.jetPulse(p.craft)){reset();return 0;}
            remaining=1.;staff=s.stock.core.revision;
        }
        processed=step;
        const auto paid=std::min(seconds,remaining);
        remaining-=paid;
        return paid;
    }
};
}
