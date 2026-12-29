#pragma once
#include "Mooring.h"

namespace Aether {
// Four indexed spans on a short arch. Both landings share a datum.
// Stop at the next detent on lost supply. Gravity is dissipated through
// the brake on descent, never returned to storage.
struct Incline {
    bool fitted=false,connected=true,centered=false,obstructed=false;
    int stop=0,direction=0;
    double leftN=0,rightN=0,mass=0,brakeHeat=0,driveHeat=0;
    static double height(int i){return .1*std::min(i,4-i);}
    double potential()const{return mass*9.81*height(stop);}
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
    bool seated()const{return stop==0||stop==4;}
    bool change(const std::string& c,Custody& stock,Passage& pad,int ballast){
        if(c=="fit track"&&!fitted&&ballast>=500&&stock.move(55,Custody::Kit,53)){
            fitted=weigh(stock);return fitted;
        }
        if(!fitted)return false;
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
        if(c=="load cart"&&seated()&&!pad.reserved&&pad.away==(stop==4)){
            if(!stock.move(307,pad.away?306:305,54))return false;
            centered=false;return weigh(stock);
        }
        if(c=="trim cart"&&seated()&&stock.parent(307)==54){
            centered=true;return weigh(stock);
        }
        if(c=="unload cart"&&seated()&&pad.loaded&&!pad.occupied){
            if(!stock.move(307,54,stop==4?306:305))return false;
            pad.away=stop==4;pad.cancelTrip();++pad.destinationRevision;
            return weigh(stock);
        }
        if((c=="depart"||c=="reverse cart")&&connected&&!obstructed&&pad.loaded&&!pad.occupied&&
           weigh(stock)&&leftN>=0&&rightN>=0&&leftN<=8&&rightN<=8){
            const int d=c=="depart"?1:-1;
            if(stop+d<0||stop+d>4)return false;
            direction=d;return true;
        }
        return false;
    }
    void advance(Id seconds,const Passage& pad,int& buffer){
        for(int i=0;direction&&seconds&&i<4;++i,--seconds){
            if(!connected||obstructed||!pad.loaded||pad.occupied){direction=0;break;}
            const auto rise=height(stop+direction)-height(stop);
            const double change=mass*9.81*rise;
            const int cost=1+int(std::ceil(std::max(0.,change)/.8));
            if(buffer<cost){direction=0;break;}
            buffer-=cost;
            driveHeat+=cost-std::max(0.,change);
            brakeHeat+=std::max(0.,-change);
            stop+=direction;
            if(seated())direction=0;
        }
    }
};
}
