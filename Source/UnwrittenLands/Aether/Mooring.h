#pragma once
#include "Custody.h"
#include "Field.h"
#include "../Quartermaster/CargoBalance.h"
#include <cmath>

namespace Aether {
struct Mooring {
    double liftLeft=490.5,liftRight=490.5,mass=100;
    int suspendedJ=0,brakeJ=0;
    // Captive yaw and surge on a sprung test berth, SI units.
    double inertia=150,yaw=0,spin=0,surge=0,speed=0,helm=0;
    double incidentJ=0,damperJ=0;
    bool canvas=false;
    double energy()const{
        return .5*(mass*speed*speed+inertia*spin*spin+18*surge*surge+6*yaw*yaw);
    }
    void moor(){
        damperJ+=energy();
        yaw=spin=surge=speed=0;
    }
    void sail(const Air& air,Id seconds){
        if(!suspendedJ||!seconds)return;
        // At most twenty paid seconds. The passive pawl catches the
        // deck at the end of flow. The air owner retains the sole clock.
        const int duration=air.kind=="fairwind"?int(std::min<Id>(seconds,air.left)):0;
        constexpr double dt=1./60;
        for(int n=0;n<duration*60;++n){
            auto current=air;current.left-=n/60;
            const auto sample=current.sample({1,1,30.,{},1,0,0,0,1},{surge,0,1},true,(n%60+.5)*dt);
            if(!sample.Valid){moor();return;}
            // Sail constrained to the berth axis. Rudder 1.8 m aft.
            const double flow=sample.Wind.x-speed;
            const double drive=canvas?.5*1.225*1.6*flow*std::abs(flow):0.;
            const double angle=yaw+helm;
            const double slip=-flow*std::sin(angle)+(sample.Wind.y+1.8*spin)*std::cos(angle);
            const double torque=-1.8*.5*1.225*.7*slip*std::abs(slip)*std::cos(helm);
            const double before=energy();
            // Implicit springs and viscous drag. End-step work of the
            // external loads bounds growth of the mechanical store.
            const double v=(mass*speed+dt*(drive-18*surge))/(mass+dt*(25+dt*18));
            const double w=(inertia*spin+dt*(torque-6*yaw))/(inertia+dt*(15+dt*6));
            const double input=dt*(drive*v+torque*w);
            if(input>air.power()*dt){moor();return;}
            speed=v;spin=w;surge+=dt*v;yaw+=dt*w;
            incidentJ+=input;damperJ+=before+input-energy();
            if(std::abs(surge)>.35||std::abs(yaw)>.5){moor();return;}
        }
        if(duration==air.left)moor();
    }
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
        inertia=body.DiagonalKgM2[2];mass=body.MassKg;liftRight=body.MomentNm[1]/4.;liftLeft=mass*9.81-liftRight;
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
    void dock(){moor();brakeJ+=suspendedJ;suspendedJ=0;}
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
