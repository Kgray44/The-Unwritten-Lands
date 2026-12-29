#pragma once
#include "Mooring.h"
#include "../Engineering/Suspension.h"

namespace Aether {
// Four indexed spans on a short arch. Both landings share a datum.
// Stop at the next detent on lost supply. Gravity is dissipated through
// the brake on descent, never returned to storage.
struct Incline {
    bool fitted=false,connected=true,centered=false,obstructed=false;
    int stop=0,direction=0;
    // Re-rig the same two falls and bogie as a captive freight cabin.
    // No passenger support. Latches carry the static load without power.
    bool vertical=false;
    int hook=0;
    Id nextHook=0;
    bool farEnd()const{return vertical?hook==4:stop==4;}
    // Two bearing pads 0.60 m apart. A kilogram of compacted spoil is
    // spread between them. Check both loaded and unloaded positions.
    double foot(int index,bool right)const{
        return 9.81*(.5+mass*(right?index:4-index)*.25);
    }
    bool traverse(int step,Id now,const Passage& pad,int ballast){
        const int to=hook+step;
        if(!vertical||stop!=4||direction||!connected||obstructed||now<nextHook||
           !pad.loaded||pad.occupied||ballast<1000||to<0||to>4||
           leftN>8||rightN>8||mass<=0||foot(to,true)>20||foot(to,false)>20)return false;
        // 0.15 m triangular stroke in one second. Peak 0.30 m/s.
        // 2 J drive allowance includes latch, losses and passive braking.
        const double kinetic=.5*mass*.30*.30;
        driveHeat+=2-kinetic;brakeHeat+=kinetic;
        hook=to;nextHook=now+1;return true;
    }
    static bool weather(double east,double north,double rain){
        if(!(std::abs(east)<=80&&std::abs(north)<=80&&rain>=0&&rain<=1))return false;
        const auto drag=Ingenuity::Flex::Drag({100*east,100*north,0},.08);
        return drag.Size()<=240.-120.*rain;
    }
    double elevation(int i)const{return vertical?.5*i:height(i);}
    bool docked()const{return !vertical||!stop;}
    bool refit(bool upright,const Custody& stock){
        if(!fitted||stop||hook||direction||connected||obstructed||vertical==upright||
           stock.parent(307)==54||stock.parent(55)!=53)return false;
        vertical=upright;return true;
    }
    double leftN=0,rightN=0,mass=0,brakeHeat=0,driveHeat=0;
    static double height(int i){return .1*std::min(i,4-i);}
    double potential()const{return mass*9.81*elevation(stop);}
    bool weigh(const Custody& stock){
        using namespace Quartermaster;
        const auto index=FindPack(stock.graph,54);
        if(index>=MaxPackNodes)return false;
        const double base=double(stock.graph.Nodes[index].Shell.MassGrams)/1000.;
        CargoPose load{307,1,{centered?100:190,0,50},{.001,.001,.001}};
        const auto body=AssessCargo(stock.graph,54,{base,{.1,0,0},{.004,.004,.004}},
            {&load,stock.parent(307)==54?1u:0u});
        if(!body.Valid)return false;
        mass=body.MassKg;
        rightN=body.MomentNm[1]/.2;leftN=mass*9.81-rightN;
        return true;
    }
    bool seated()const{return vertical?(!stop&&(hook==0||hook==4)):(stop==0||stop==4);}
    bool change(const std::string& c,Custody& stock,Passage& pad,int ballast){
        if(c=="fit track"&&!fitted&&ballast>=500&&stock.move(55,Custody::Kit,53)){
            fitted=weigh(stock);return fitted;
        }
        if(!fitted)return false;
        if(c=="rig cabin"||c=="restore track")return refit(c=="rig cabin",stock);
        if(c=="open breaker"||c=="close breaker"){
            connected=c=="close breaker";if(!connected)direction=0;
            return true;
        }
        if(c=="obstruct"||c=="clear track"){
            obstructed=c=="obstruct";if(obstructed)direction=0;
            return true;
        }
        if(c=="stop cart"){direction=0;return true;}
        if(direction)return false;
        if(c=="load cart"&&seated()&&!pad.reserved&&pad.away==farEnd()){
            if(!stock.move(307,pad.away?306:305,54))return false;
            centered=false;return weigh(stock);
        }
        if(c=="trim cart"&&seated()&&stock.parent(307)==54){
            centered=true;return weigh(stock);
        }
        if(c=="unload cart"&&seated()&&pad.loaded&&!pad.occupied){
            if(!stock.move(307,54,farEnd()?306:305))return false;
            pad.away=farEnd();pad.cancelTrip();++pad.destinationRevision;
            return weigh(stock);
        }
        const bool up=vertical?c=="raise cabin":c=="depart";
        const bool down=vertical?c=="lower cabin":c=="reverse cart";
        // The governor controls descent with the breaker open.
        if((up||down)&&(!vertical||!hook||hook==4)&&(connected||(vertical&&down))&&!obstructed&&pad.loaded&&!pad.occupied&&
           weigh(stock)&&leftN>=0&&rightN>=0&&leftN<=8&&rightN<=8){
            const int d=up?1:-1;
            if(stop+d<0||stop+d>4)return false;
            direction=d;return true;
        }
        return false;
    }
    void advance(Id seconds,const Passage& pad,int& buffer){
        for(int i=0;direction&&seconds&&i<4;++i,--seconds){
            const bool passive=vertical&&direction<0;
            if((!connected&&!passive)||obstructed||!pad.loaded||pad.occupied){direction=0;break;}
            const auto rise=elevation(stop+direction)-elevation(stop);
            const double change=mass*9.81*rise;
            const int cost=passive?0:1+int(std::ceil(std::max(0.,change)/.8));
            if(buffer<cost){direction=0;break;}
            buffer-=cost;
            driveHeat+=cost-std::max(0.,change);
            brakeHeat+=std::max(0.,-change);
            stop+=direction;
            if(!stop||stop==4)direction=0;
        }
    }
};
}
