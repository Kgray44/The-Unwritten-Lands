#pragma once
#include "Outing.h"
#include "Carrier.h"
#include "Incline.h"
#include "Spar.h"
#include <string_view>
#include <sstream>

namespace Aether {
// A closed five-litre teaching race at the shore. The creek is a siting
// condition, never an infinite or implicitly shared energy reservoir.
struct Works {
    static constexpr double head=1.1,gravity=9.80665,potential=5*gravity*head;
    static constexpr int capacity=200;
    int buffer=0,upperG=0,cycles=0,heatRoom=0,foodHeat=100;
    int weightJ=0,signal=0,plateJ=0;
    // Separate vented stores, 1 m² each. The teaching bath stays closed.
    int inlet=-1,tail=-1,fallMm=0,headerMl=0,basinMl=0,gardenMl=0,rootMl=0,cuffMl=0;
    Id divertedMl=0,waterRevision=0;
    bool balanced()const{
        return (cuffMl==0||cuffMl==2)&&basinMl<=30000-cuffMl&&headerMl>=0&&headerMl<=30000&&basinMl>=0&&basinMl<=30000&&
            gardenMl>=0&&gardenMl<=2000&&rootMl>=0&&
            divertedMl==Id(headerMl)+cuffMl+basinMl+gardenMl+rootMl;
    }
    bool turning=false,installed=false,feeding=false,jam=false,sensor=true,automatic=false;
    bool watching=false,flue=false;
    double wasteJ=0;
    Carrier packet;
    Incline rail;
    Spar spar;
    static constexpr const char* actions[]={
        "fit wheel","feed","isolate","bank soil","pump","gate","brake","release brake",
        "heater","fridge","greenhouse","plant","disconnect probe","attach probe","thermostat",
        "cinder hearth","cinder snow","cinder basin","cinder dome","ember","dry cloth","collect dew","lift water","lower water","cool bath","ice lid","test sled","exit sled",
        "induce","bell","shield","raise weight","release weight","lower weight","image",
        "mark pad","send parcel","block pad","clear pad","open pad","close pad",
        "fit track","load cart","trim cart","depart","unload cart","reverse cart","stop cart",
        "open breaker","close breaker","obstruct","clear track","water garden","arm garden","disarm garden","open flue","close flue","rig cabin","raise cabin","lower cabin","restore track","sustain bell","damp bell","warm plate","serve meal","slide hook","return hook",
        "mount crane 101","mount crane 102","mount courier 101","mount courier 102",
        "sling parcel","cross span","catch spar","receive parcel","unlash",
        "sling core","dock core","lower core","charge dock"};
    static bool recognizes(std::string_view cmd){
        return std::find(std::begin(actions),std::end(actions),cmd)!=std::end(actions);
    }
    bool active(const Outing& s)const{
        return installed&&(spar.remaining||plateJ||(flue&&sensor&&s.fireJ>=10&&heatRoom<=32)||rail.direction||feeding||s.iceG||s.vibrationJ||s.projection||signal||
            (automatic&&sensor&&s.pondG&&!s.iceG&&s.waterHeatJ<=35&&s.dc.cell.StoredJ>=5));
    }
    int water(const Outing& s)const{
        return upperG+s.pondG+s.sphereG+s.iceG+s.plantWaterG;
    }
    void settle(Outing& s,int& core,int peak,Id seconds){
        if(!installed||!seconds)return;
        // One watt of conductive loss from the enclosed warming plate.
        const int lost=int(std::min<Id>(seconds,plateJ));
        plateJ-=lost;wasteJ+=lost;
        rail.advance(seconds,s,buffer);
        spar.settle(seconds,wasteJ);
        if(feeding){
            const int draw=std::min({core,capacity-buffer,int(std::min<Id>(seconds,capacity))*peak});
            buffer+=draw;core-=draw;
            if(!core||buffer==capacity)feeding=false;
        }
        if(flue&&sensor){
            // 10 W damper with an 80% exchanger. Stop before overheating
            // the room. A missing probe closes the damper without a draw.
            const int pulses=std::min({int(std::min<Id>(seconds,5)),std::max(0,40-heatRoom)/8,s.fireJ/10});
            s.fireJ-=10*pulses;heatRoom+=8*pulses;wasteJ+=2*pulses;
        }
        if(automatic&&sensor&&s.pondG&&!s.iceG){
            // A real thermostat duty cycle, 5 W for at most eight seconds.
            const int pulses=std::min({int(std::min<Id>(seconds,8)),std::max(0,40-s.waterHeatJ)/5,
                int(s.dc.cell.StoredJ/5)});
            s.dc.cell.StoredJ-=5*pulses;s.waterHeatJ+=5*pulses;
        }
        signal-=int(std::min<Id>(seconds,signal));
    }
    static bool meshed(bool brake);
    // Return required joules or refuse. Caller stages the complete slot
    // including pack, physical load, history and DC ledger before publishing.
    int propose(const std::string& c,Outing& s,Custody& stock,bool linked,Id worldSecond=0){
        if(c=="fit wheel"&&!installed&&meshed(false)&&stock.move(52,Custody::Kit,53)){
            installed=true;return 0;
        }
        if(!installed)return -1;
        if(c.starts_with("exposure ")){
            if(signal)return -1;
            const int cost=packet.transfer(c,s,s.wardJ,wasteJ);
            if(cost>0){signal=1;turning=false;}
            return cost;
        }
        if(c=="arm garden"&&!watching&&sensor&&s.rainG&&s.wardJ>=10){watching=true;return 0;}
        if(c=="disarm garden"&&watching){watching=false;return 0;}
        if(c=="open flue"&&!flue&&sensor&&s.fireJ>=10&&heatRoom<=32){flue=true;return 0;}
        if(c=="close flue"&&flue){flue=false;return 0;}
        if(c=="brake"||c=="release brake"){jam=c=="brake";return 0;}
        if(c=="bank soil"&&s.soilG>=500){s.soilG-=500;s.bermG+=500;wasteJ+=10;return 10;}
        if(c=="pump"&&s.bermG>=500&&!upperG&&s.pondG==5000&&!s.waterHeatJ){
            s.pondG-=5000;upperG=5000;wasteJ+=70-potential;return 70;
        }
        if(c=="gate"&&!signal&&upperG==5000&&!s.pondG&&!s.waterHeatJ&&meshed(jam)){
            const int input=s.dc.transfer(true);
            if(input<=0||input>potential*.8||s.dc.cell.Tripped||s.dc.cell.StoredJ>300)return -1;
            wasteJ+=potential-input;s.pondG=upperG;upperG=0;++cycles;signal=1;turning=true;
            return 0;
        }
        if(c=="disconnect probe"||c=="attach probe"){sensor=c=="attach probe";return 0;}
        if(c=="thermostat"&&sensor&&!s.iceG){automatic=!automatic;return 0;}
        if(c=="heater"&&s.dc.cell.StoredJ>=10&&s.pondG&&!s.iceG){
            s.dc.cell.StoredJ-=10;s.waterHeatJ+=10;return 0;
        }
        if(c=="fridge"&&s.dc.cell.StoredJ>=10&&foodHeat>=20){
            s.dc.cell.StoredJ-=10;foodHeat-=20;heatRoom+=30;return 0;
        }
        if(c=="warm plate"&&sensor&&heatRoom>=20&&!plateJ&&foodHeat<100){
            heatRoom-=20;plateJ=18;wasteJ+=2;return 0;
        }
        if(c=="serve meal"&&plateJ&&foodHeat<100){
            const int transfer=std::min(100-foodHeat,plateJ);
            plateJ-=transfer;foodHeat+=transfer;return 0;
        }
        if(c=="greenhouse"&&heatRoom>=20&&s.pondG&&!s.iceG){
            heatRoom-=20;s.waterHeatJ+=20;return 0;
        }
        if(c=="plant"&&s.waterHeatJ>=20&&s.pondG>=100&&s.nutrients>0&&s.habitat){
            const Artisan::GrowthInterval step{s.plot.World,s.plot.Member,s.plot.Generation,s.plot.Revision,
                s.plot.Epoch,s.plot.Epoch+1,2,2,14-s.plot.VolumeCm3};
            auto grown=Artisan::Grow(s.plot,step,{true,true,true,true,s.habitat});
            if(grown.Status!=Artisan::GrowthStatus::Applied||grown.State.LastAddedCm3!=2)return -1;
            s.plot=grown.State;s.pondG-=100;s.plantWaterG+=100;--s.nutrients;
            s.waterHeatJ-=20;wasteJ+=30;return 10;
        }
        if(c=="water garden"&&gardenMl>=100&&s.nutrients>0&&s.habitat){
            const Artisan::GrowthInterval step{s.plot.World,s.plot.Member,s.plot.Generation,s.plot.Revision,
                s.plot.Epoch,s.plot.Epoch+1,2,2,14-s.plot.VolumeCm3};
            auto grown=Artisan::Grow(s.plot,step,{true,true,true,true,s.habitat});
            if(grown.Status!=Artisan::GrowthStatus::Applied||grown.State.LastAddedCm3!=2)return -1;
            s.plot=grown.State;gardenMl-=100;rootMl+=100;--s.nutrients;++waterRevision;
            return 0;
        }
        if(c=="ember"&&!s.fireJ&&s.fuelJ){
            s.fireJ=80+s.fuelJ;s.fuelJ=0;wasteJ+=20;return 100;
        }
        if(c=="dry cloth")return s.weather("dry");
        if(c=="collect dew")return s.weather("condense");
        if(c=="lift water")return s.weather("sphere");
        if(c=="lower water")return s.weather("return");
        if(c=="cool bath")return s.weather("cool");
        if(c=="ice lid"&&!automatic)return s.weather("freeze");
        if(c=="test sled")return s.weather("cross");
        if(c=="exit sled")return s.weather("exit");
        if(c=="induce"&&!signal){
            signal=1;turning=false;
            const auto cost=s.dc.transfer(true);
            return s.dc.cell.Tripped||s.dc.cell.StoredJ>300?-1:cost;
        }
        if(c=="bell"&&s.dc.cell.StoredJ>=10&&!s.vibrationJ){
            s.dc.cell.StoredJ-=10;s.vibrationJ=10;return 0;
        }
        // Drive the installed chime only while it still vibrates. The
        // paid impulse needs a probe and a live cell. Muting is passive.
        if(c=="sustain bell"&&sensor&&s.vibrationJ>0&&s.vibrationJ<=6&&
           !s.dc.cell.Tripped&&s.dc.cell.StoredJ>=5){
            s.dc.cell.StoredJ-=5;s.vibrationJ+=4;wasteJ+=1;return 0;
        }
        if(c=="damp bell"&&s.vibrationJ){
            wasteJ+=s.vibrationJ;s.vibrationJ=0;return 0;
        }
        if(c=="shield"&&s.wardJ<50){const int cost=50-s.wardJ;s.wardJ=50;return cost;}
        if(c=="raise weight"&&!weightJ&&s.bermG>=500){
            // 10 kg guided mass with a passive pawl. 50 J is 0.510 m.
            weightJ=50;wasteJ+=10;return 60;
        }
        if(c=="lower weight"&&weightJ){wasteJ+=weightJ;weightJ=0;return 0;}
        if(c=="release weight"&&weightJ&&s.wardJ==50){
            reaction+=std::sqrt(2.*10*weightJ);wasteJ+=weightJ+s.wardJ;
            s.wardJ=weightJ=0;return 0;
        }
        if(c=="image"&&!s.projection){s.projection=20;return 20;}
        if((c=="slide hook"||c=="return hook")&&stock.parent(55)==53&&rail.weigh(stock)&&
           rail.traverse(c=="slide hook"?1:-1,worldSecond,s,s.bermG))return 2;
        if(spar.member()&&(c=="fit track"||c=="mark pad"||c=="send parcel"))return -1;
        if(rail.change(c,stock,s,s.bermG))return 0;
        if(linked&&stock.parent(307)!=54){
            if(c=="mark pad")return s.change("clear",false)?0:-1;
            if(c=="block pad"||c=="clear pad")return s.change(c=="block pad"?"occupy":"vacate",false)?0:-1;
            if(c=="open pad"||c=="close pad")return s.change(c=="open pad"?"stream in":"stream out",false)?0:-1;
            if(c=="send parcel"){
                const auto cost=s.commit(stock);
                if(cost>=0)wasteJ+=cost;
                return cost;
            }
        }
        return -1;
    }
    double reaction=0;
    std::string report(const Outing& s)const{
        std::ostringstream out;
        if(flue)out<<(sensor?"flue regulated | ":"flue closed, sensor unknown | ");
        if(watching)out<<(sensor?"watching rain | ":"ward sensor unknown | ");
        if(packet.divertedG)out<<"garden gutter "<<packet.divertedG<<" g | ";
        if(divertedMl)out<<"header "<<headerMl<<" mL, basin "<<basinMl<<" mL, garden "<<gardenMl<<" mL, roots "<<rootMl<<" mL | ";
        out<<"buffer "<<buffer<<" J"<<(feeding?" charging":"")<<" | race "<<upperG<<"/"<<s.pondG
           <<" g, "<<cycles<<" turns"<<(jam?" braked":"")<<" | ballast "<<s.bermG<<" g | cell "<<s.dc.cell.StoredJ
           <<" J | bath "<<s.waterHeatJ<<" J"<<(sensor?(automatic?" auto":" manual"):" sensor unknown")
           <<" | ice "<<s.thickness()<<" mm"<<(s.crossing?" sled on ice":"")<<" | sphere "<<s.sphereG<<" g"
           <<" | fire "<<s.fireJ<<" J, cloth "<<s.wetG<<" g, dew "<<s.runoffG<<" g"
           <<" | plate "<<plateJ<<" J, food "<<foodHeat<<" J, room "<<heatRoom<<" J | plant "<<s.plot.VolumeCm3
           <<" cm3 | pawl "<<weightJ<<" J, ward "<<s.wardJ<<" J, support "<<reaction
           <<" Ns | bell "<<s.vibrationJ<<" J, image "<<s.projection<<" s | parcel "<<(s.away?"far":"near");
        if(rail.vertical)out<<" | hook "<<rail.hook*15<<" cm, feet "<<rail.foot(rail.hook,false)<<"/"<<rail.foot(rail.hook,true)<<" N";
        if(rail.fitted)out<<(rail.vertical?" | captive cabin ":" | cart ")<<rail.stop<<"/4 "<<(rail.direction?"moving":"latched")
            <<" height "<<rail.elevation(rail.stop)<<" m, supports "<<rail.leftN<<"/"<<rail.rightN<<" N, brake "<<rail.brakeHeat<<" J";
        if(packet.radiated)out<<" | offset "<<packet.drift<<" m, delivered "<<packet.received
            <<" J, rain "<<packet.intercepted<<" J, snow "<<s.snowG<<" g, runoff "<<s.runoffG<<" g";
        if(packet.divertedG)out<<" | garden drain "<<packet.divertedG<<" g";
        return out.str();
    }
};
}
