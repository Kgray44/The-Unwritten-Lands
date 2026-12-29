#pragma once
#include "Orbit.h"

namespace Aether {
// The guest can lend a drawing, never the authority to send a light.
// Disconnect before acceptance discards the sketch with its invitation.
struct WingPartner {
    Seat reader{};
    Id nonce=0,world=0,host=0,rules=0,serial=0,study=0;
    std::string sketch;
    static bool available(const Session& s){
        return s.host&&s.awake&&s.assistance&&s.links&&s.alteration&&!s.equipped&&s.safeRules()&&
            !s.pool.charge&&s.pool.size()>=3&&s.pool.owner==Custody::Maker&&s.path.count>=3;
    }
    bool offer(const Session& s,Seat owner,Seat guest,Id token){
        if(nonce||!token||!available(s)||owner.player!=Custody::Maker||guest.player!=Custody::Guest||
           !guest.connection||!owner.connection||owner.connection==guest.connection)return false;
        *this={guest,token,s.stock.graph.World,s.host,s.revision,s.log.size()+1,s.pool.identity,{}};
        return true;
    }
    bool current(const Session& s)const{
        return nonce&&available(s)&&world==s.stock.graph.World&&host==s.host&&rules==s.revision&&
               serial==s.log.size()+1&&study==s.pool.identity;
    }
    bool answer(const Session& s,Seat sender,Id token,Id seq,const std::string& code){
        if(!nonce||token!=nonce||sender!=reader||seq!=(sketch.empty()?1u:2u))return false;
        if(code=="release"){*this={};return true;}
        if(!current(s)||!sketch.empty()||!Swallow::fits(s.pool,code))return false;
        sketch=code;
        return true;
    }
    bool keep(Session& s,Seat sender){
        if(sender!=reader||!current(s)||sketch.empty()||!s.acceptWing(sketch))return false;
        *this={};
        return true;
    }
};
}
