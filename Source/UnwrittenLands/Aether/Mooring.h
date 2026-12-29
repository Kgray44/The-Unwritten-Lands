#pragma once
#include "Custody.h"
#include "../Quartermaster/CargoBalance.h"
#include <cmath>

namespace Aether {
struct Mooring {
    double liftLeft=490.5,liftRight=490.5,mass=100;
    int suspendedJ=0,brakeJ=0;
    // Measured from the left end of the four metre cradle.
    bool measure(const Custody& stock,bool trim){
        using namespace Quartermaster;
        std::array<CargoPose,4> poses{};
        std::size_t count=0;
        for(Id item=301;item<=304;++item)if(stock.parent(item)==300){
            poses[count]={item,item+100,{trim?2000:3000,0,int(count)*250},{.25,.25,.25}};
            ++count;
        }
        auto body=AssessCargo(stock.graph,300,{100,{2,0,0},{50,150,150}},
            std::span<const CargoPose>(poses.data(),count));
        if(!body.Valid)return false;
        mass=body.MassKg;liftRight=body.MomentNm[1]/4.;liftLeft=mass*9.81-liftRight;
        centered=trim;
        return true;
    }
    bool centered=false;
    bool cargo(Custody& stock,bool load){
        if(suspendedJ)return false;
        auto pending=stock;
        for(Id item=301;item<=304;++item){
            if(pending.parent(item)!=(load?299:300))continue;
            if(!pending.move(item,load?299:300,load?300:299)||!measure(pending,centered))return false;
            stock=pending;return true;
        }
        return false;
    }
    // Bench test on captive rails, 10 cm stroke and passive lowering brake.
    int hoist(){
        if(suspendedJ||liftLeft>800||liftRight>800)return -1;
        suspendedJ=int(std::ceil(mass*9.81*.1));
        return suspendedJ;
    }
    void dock(){brakeJ+=suspendedJ;suspendedJ=0;}
};

struct Passage {
    bool away=false,guestAway=false,invited=false,consented=false;
    bool loaded=true,occupied=false,clear=false;
    Id destinationRevision=1,reserved=0;
    void cancelTrip(){reserved=0;consented=invited=clear=false;}
    bool change(const std::string& c,bool guest){
        if(guest){
            if(c=="board"&&invited&&!consented&&guestAway==away){consented=true;return true;}
            if((c=="leave link"||c=="disconnect")&&invited){cancelTrip();return true;}
            return false;
        }
        if(c=="invite link"&&!invited&&guestAway==away){invited=true;return true;}
        if(c=="cancel link"){cancelTrip();return true;}
        if(c=="clear"&&loaded&&!occupied){clear=true;reserved=destinationRevision;return true;}
        if(c=="block"||c=="occupy"||c=="vacate"||c=="stream out"||c=="stream in"){
            if(c=="occupy"||c=="vacate")occupied=c=="occupy";
            if(c=="stream out"||c=="stream in")loaded=c=="stream in";
            ++destinationRevision;cancelTrip();return true;
        }
        return false;
    }
    int commit(Custody& stock){
        if(!reserved||reserved!=destinationRevision||!clear||occupied||!loaded||(invited&&!consented))return -1;
        if(!stock.move(307,away?306:305,away?305:306))return -1;
        away=!away;
        if(consented)guestAway=away;
        cancelTrip();
        return 50;
    }
};
}
