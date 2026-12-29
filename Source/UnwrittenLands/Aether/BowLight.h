#pragma once
#include "FirstLight.h"

namespace Aether {
// Read from the current host attachment on every frame. The first version
// has no passenger consent protocol, so a second seat vetoes operation.
struct Helm {
    Id world=0,craft=0;
    bool pilot=false,exclusive=false,attached=false,clear=false;
};
struct BowLight {
    Id craft=0,start=0,until=0,last=0;
    bool armed=false;
    void reset(){*this={};}
    bool light(Session& s,Helm at,Id now,bool held){
        if(!s.awake||!s.host||at.world!=s.stock.graph.World||!at.craft||!at.pilot||
           !at.exclusive||!at.attached||!at.clear||now<last||now>UINT64_MAX-30000||
           (craft&&at.craft!=craft)){reset();return false;}
        last=now;
        if(!held){reset();armed=true;craft=at.craft;last=now;return false;}
        if(!armed||!s.safeRules()||s.equipped||!s.stock.complete(s.shaft)){
            reset();return false;
        }
        if(now<until)return true;
        // Pay one interval before emitting. Never bill frames missed in
        // a long pause. A dropped lease requires a new release and press.
        if(!until)start=now;
        if(now-start>=30000||(until&&now-until>250)||!s.bowPulse()){
            reset();return false;
        }
        until=now+1000;return true;
    }
};
}
