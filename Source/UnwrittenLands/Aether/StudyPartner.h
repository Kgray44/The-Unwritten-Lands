#pragma once
#include "Orbit.h"

namespace Aether {
// A one-use invitation to annotate three marks on the maker's page.
// No location, inventory, effect activation or reusable grant travels.
struct StudyPartner {
    Seat reader{};
    Id nonce=0,world=0,host=0,rules=0,serial=0;
    std::array<int,3> marks{};
    bool offer(const Session& s,Seat owner,Seat guest,Id token){
        if(nonce||!token||owner.player!=Custody::Maker||guest.player!=Custody::Guest||
           !guest.connection||!owner.connection||owner.connection==guest.connection||
           !s.host||!s.awake||!s.assistance||!s.alteration||!s.safeRules()||
           !s.fall.complete()||s.fall.learned||s.equipped)return false;
        *this={guest,token,s.stock.graph.World,s.host,s.revision,s.log.size()+1,s.fall.echo};
        return true;
    }
    bool answer(Session& s,Seat sender,Id token,Id sequence,const std::string& c){
        if(!nonce||nonce!=token||sender!=reader||sequence!=1)return false;
        if(c=="release"){*this={};return true;}
        if(!c.starts_with("sketch ")||!FallStudy::action(c))return false;
        const auto pending=*this;
        *this={};
        return s.awake&&s.assistance&&!s.equipped&&s.stock.graph.World==pending.world&&
            s.host==pending.host&&s.revision==pending.rules&&s.fall.echo==pending.marks&&
            s.log.size()+1==pending.serial&&s.submit(pending.serial,c).ok;
    }
};
}
