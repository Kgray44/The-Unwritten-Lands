#pragma once
#include "Orbit.h"

namespace Aether {
// One live grant per hull. The transport supplies connection identity,
// authoritative contact and the fixed practice passenger load (60 kg).
class DeckCrew {
    Seat passenger{};
    Id world=0,rules=0,ticket=0,deadline=0,next=1;
public:
    Id invite(Session& s,Seat owner,Seat other,Focus contact={}){
        if(ticket&&!s.deck.invited&&!s.deck.guest)*this={};
        if(ticket||owner.player!=9||other.player!=10||!owner.connection||!other.connection||
           owner.connection==other.connection||!s.assistance||!s.awake||s.host||
           !s.submit(s.log.size()+1,"invite aboard",contact,owner.player).ok)return 0;
        passenger=other;world=s.stock.graph.World;rules=s.revision;ticket=s.log.size();
        deadline=s.elapsed+10;next=1;
        return ticket;
    }
    bool leave(Session& s,Seat sender){
        if(!ticket||sender!=passenger)return false;
        if(s.stock.graph.World==world&&(s.deck.guest||s.deck.invited)&&
           !s.submit(s.log.size()+1,"sera release deck",{},sender.player).ok&&
           !s.submit(s.log.size()+1,"lost footing").ok)return false;
        *this={};return true;
    }
    bool reply(Session& s,Seat sender,Id grant,Id serial,const std::string& action,Focus contact={}){
        if(!ticket||sender!=passenger||grant!=ticket||serial!=next||world!=s.stock.graph.World)return false;
        if(action=="release")return leave(s,sender);
        if(!s.awake||!s.assistance||rules!=s.revision||(!s.deck.guest&&s.elapsed>=deadline)){
            leave(s,sender);return false;
        }
        if(action!="accept deck"&&action!="walk fore"&&action!="walk aft"&&
           action!="walk left"&&action!="walk right")return false;
        if(!s.submit(s.log.size()+1,"sera "+action,contact,sender.player).ok)return false;
        ++next;return true;
    }
};
}
