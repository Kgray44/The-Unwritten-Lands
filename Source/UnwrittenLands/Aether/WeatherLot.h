#pragma once
#include <algorithm>
#include <cstdint>
#include <string>

namespace Aether {
// Bench-scale receiver at zero Celsius. Quantities are integral grams
// and joules. Rain is routed to the pan. A separate cloth holds 1 g
// at room temperature. Its evaporation is powered by dry kindling.
struct WeatherLot {
    int pondG=5000,sphereG=0,iceG=0,iceSeconds=0,sinkJ=400000;
    int heatJ=0,fireJ=0,wetG=1,vapourG=0,fuelJ=4900;
    int snowG=2,rainG=2,runoffG=0,snowHeatJ=0,waterHeatJ=0;
    bool crossing=false,protectedPlot=true;
    enum class Medium { Timber, Pond, Snow, Rain, Wind };
    Medium target=Medium::Timber;
    // Small instrumented patch 0.10 m^2, not an avatar-scale walkway.
    // Fictional proof load in grams, quadratic in thickness (mm).
    double thickness()const{return iceG/91.7;}
    double proofG()const{return 10*thickness()*thickness();}
    void thaw(std::uint64_t seconds){
        if(!iceG)return;
        const int step=int(std::min<std::uint64_t>(seconds,iceSeconds));
        iceSeconds-=step;
        const int melt=iceG-1000*iceSeconds/60;
        pondG+=melt;iceG-=melt;sinkJ+=334*melt;
        if(crossing&&proofG()<500)crossing=false; // land test sled on shore rail
    }
    int weather(const std::string& c){
        if(c=="permit"||c=="protect"){protectedPlot=c=="protect";return 0;}
        if(c=="timber"){target=Medium::Timber;return 0;}
        if(c=="pond"){target=Medium::Pond;return 0;}
        if(c=="snow"){target=Medium::Snow;return 0;}
        if(c=="rain"){target=Medium::Rain;return 0;}
        if(c=="windward"){target=Medium::Wind;return 0;}
        if(c=="kindle"){
            if(protectedPlot)return -1;
            switch(target){
            case Medium::Timber:
                if(fireJ||!fuelJ)return -1;
                fireJ=80+fuelJ;fuelJ=0;heatJ+=20;break;
            case Medium::Pond:
                if(!pondG)return -1;
                waterHeatJ+=100;break;
            case Medium::Snow:
                if(!snowG)return -1;
                snowHeatJ+=100;
                if(snowHeatJ>=334){snowHeatJ-=334;--snowG;++runoffG;}
                break;
            case Medium::Rain:
                if(!rainG)return -1;
                --rainG;++runoffG;waterHeatJ+=85;heatJ+=15;break;
            case Medium::Wind:heatJ+=100;break;
            }
            return 100;
        }
        if(c=="dry"&&fireJ>=2450&&wetG){fireJ-=2450;--wetG;++vapourG;return 0;}
        if(c=="condense"&&vapourG&&sinkJ>=2450){
            --vapourG;++runoffG;sinkJ-=2450;heatJ+=5;return 5;
        }
        if(c=="sphere"&&pondG>=1000&&!sphereG&&!waterHeatJ){
            pondG-=1000;sphereG=1000;heatJ+=10;return 20;
        }
        if(c=="return"&&sphereG){pondG+=sphereG;sphereG=0;heatJ+=10;return 0;}
        if(c=="cool"&&waterHeatJ&&sinkJ>=waterHeatJ){
            sinkJ-=waterHeatJ;waterHeatJ=0;heatJ+=5;return 5;
        }
        if(c=="freeze"&&pondG>=1000&&sinkJ>=334000&&!iceG&&!waterHeatJ){
            pondG-=1000;iceG=1000;iceSeconds=60;sinkJ-=334000;heatJ+=15;return 15;
        }
        if(c=="cross"&&proofG()>=500&&!crossing){crossing=true;return 0;}
        if(c=="exit"&&crossing){crossing=false;return 0;}
        return -1;
    }
};
}
