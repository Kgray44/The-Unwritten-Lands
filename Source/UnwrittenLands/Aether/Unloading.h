#pragma once
#include "Orbit.h"

namespace Aether {
// Connection-scoped permission for one physical pad transfer. The pad
// receives the goods. The visitor gets neither inventory nor helm access.
class Unloading {
    Seat receiver{};
    bool crystal=false;
    Id grant=0,world=0,host=0,revision=0,destination=0,rules=0,step=0;
public:
    bool active()const{return grant!=0;}
    bool decline(Seat sender,Id nonce){
        if(!grant||nonce!=grant||receiver!=sender)return false;
        cancel();return true;
    }
    void cancel(){*this={};}
    bool offer(const Session& s,Seat owner,Seat guest,Id nonce,Focus focus,bool core=false){
        const auto& spar=s.works.spar;
        if(owner.player!=Custody::Maker||guest.player!=Custody::Guest||!guest.connection||
           !owner.connection||owner.connection==guest.connection||!nonce||grant||!s.awake||
           !s.host||!s.assistance||!s.alteration||(core?!spar.atDestination():!spar.loaded)||spar.remaining||!spar.far||
           !focus.allowed||!focus.near||!focus.clear||!focus.aimed||!s.site.loaded||
           s.site.occupied||!spar.valid(s.stock))return false;
        crystal=core;receiver=guest;grant=nonce;world=s.stock.graph.World;host=s.host;rules=s.revision;
        revision=s.stock.graph.Revision;destination=s.site.destinationRevision;step=s.log.size()+1;
        return true;
    }
    bool accept(Session& s,Seat sender,Id nonce,Focus focus,bool core=false){
        if(!grant||nonce!=grant||sender!=receiver||core!=crystal)return false;
        const bool same=world==s.stock.graph.World&&host==s.host&&rules==s.revision&&s.assistance&&
            revision==s.stock.graph.Revision&&destination==s.site.destinationRevision&&step==s.log.size()+1;
        const Id serial=step;
        cancel();
        return same&&s.submit(serial,core?"dock core":"receive parcel",focus).ok;
    }
};
}
