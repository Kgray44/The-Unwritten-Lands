#pragma once
#include "FirstLight.h"

namespace Aether {
// Connection identities come from the owner, never the message body.
// No saved session grants a new connection an old seat.
struct Seat {
    Id player=0,connection=0;
    bool operator==(const Seat&)const=default;
};
struct Orbit {
    enum class Reply { Accept,Decline,Revoke };
    struct Ticket {
        Id world=0,socket=0,epoch=0,serial=0;
        bool operator==(const Ticket&)const=default;
    };
    explicit Orbit(Id epoch):generation(epoch){}
    std::optional<Ticket> invite(Session& s,Seat sender,Seat owner,Seat other,Focus target){
        if(!generation||!s.host||!s.awake||!s.assistance||s.mote!=1||!s.equipped||
           owner!=sender||!owner.player||!owner.connection||!other.player||!other.connection||
           other.player==owner.player||other.connection==owner.connection||
           !target.allowed||!target.near||!target.clear||!target.aimed||
           s.log.size()>=6700||s.save().size()>17800)return {};
        if(!s.orbitEvent("invite"))return {};
        current={s.stock.graph.World,s.host,generation,s.log.size()};
        guest=other;
        return current;
    }
    bool reply(Session& s,Seat sender,Ticket offered,Reply response,Focus target={}){
        if(!current.serial||offered!=current||sender!=guest||!matches(s))return false;
        if(response==Reply::Accept){
            if(!target.allowed||!target.clear||!target.near||!target.aimed||!s.assistance)return false;
            if(s.mote==4)return true;
            return s.orbitEvent("accept");
        }
        if(response!=Reply::Decline&&response!=Reply::Revoke)return false;
        if(!s.orbitEvent(response==Reply::Decline?"decline":"revoke"))return false;
        current={};guest={};return true;
    }
    bool disconnect(Session& s,Seat sender){
        return reply(s,sender,current,s.mote==4?Reply::Revoke:Reply::Decline);
    }
    std::optional<Seat> recipient(const Session& s)const{
        if(s.mote==4&&matches(s))return guest;
        return {};
    }
private:
    Id generation;
    Seat guest{};
    Ticket current{};
    bool matches(const Session& s)const{
        return generation&&current.epoch==generation&&s.host==current.socket&&
            current.world==s.stock.graph.World&&current.serial==s.invitation&&s.awake;
    }
};
}
