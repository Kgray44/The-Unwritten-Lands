#pragma once
#include "WeatherLot.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <sstream>

namespace Aether {
// A field-supported heat packet across the closed tray. One tenth of
// a kilogram equivalent at sqrt(40) m/s. Thermal, kinetic, light and
// pressure share the same 100 J. No destructive terrain permissions.
struct Exposure {
    int crossCmS=0,rainPermille=0;
    static std::optional<Exposure> measured(double wind,double rain){
        if(!(wind>=-80&&wind<=80&&rain>=0&&rain<=1))return {};
        return Exposure{int(std::round(wind*100)),int(std::round(rain*1000))};
    }
    std::string stamp(const std::string& aim)const{
        return "exposure "+aim+" "+std::to_string(crossCmS)+" "+std::to_string(rainPermille);
    }
};
struct Carrier {
    double drift=0;
    int intercepted=0,received=0,radiated=0,impact=0;
    int rainHeat=0,divertedG=0;
    bool missed=false;
    int transfer(const std::string& command,WeatherLot& s,int& ward,double& waste){
        std::istringstream in(command.substr(9));
        Exposure e;
        std::string target;
        if(!(in>>target>>e.crossCmS>>e.rainPermille)||e.crossCmS < -8000||e.crossCmS>8000||
           e.rainPermille<0||e.rainPermille>1000||command!=e.stamp(target))return -1;
        if(target=="dome"){
            if(!e.rainPermille||!s.rainG||ward<10)return -1;
            --s.rainG;++divertedG;ward-=10;waste+=10;return 0;
        }
        if((target!="hearth"&&target!="snow"&&target!="basin")||
           (target=="hearth"&&(!s.fuelJ||s.fireJ))||(target=="basin"&&(!s.pondG||s.iceG))||
           (target=="snow"&&!s.snowG))return -1;
        // Linear air-relative drag, dv/dt = (air - v)/tau. The 0.8 m
        // tray has a 12 cm half-width and a passive backstop.
        constexpr double tau=.35;
        const double time=-tau*std::log(1.-.8/(tau*std::sqrt(40.)));
        drift=e.crossCmS*.01*(time-tau*(1.-std::exp(-time/tau)));
        missed=std::abs(drift)>.12;
        intercepted=s.rainG?80*e.rainPermille/1000:0;
        if(intercepted){--s.rainG;++s.runoffG;rainHeat+=intercepted;}
        received=missed?0:90-intercepted;
        radiated=6;impact=4;
        waste+=radiated+impact+(missed?90-intercepted:0);
        if(target=="hearth"){
            if(received>=70){s.fireJ=s.fuelJ+received;s.fuelJ=0;}
            else waste+=received;
        }else if(target=="basin")s.waterHeatJ+=received;
        else{
            s.snowHeatJ+=received;
            if(s.snowHeatJ>=334){s.snowHeatJ-=334;--s.snowG;++s.runoffG;}
        }
        return 100;
    }
};
}
