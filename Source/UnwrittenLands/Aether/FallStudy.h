#pragma once
#include "Custody.h"
#include "Works.h"
#include <array>
#include <cmath>
#include <sstream>

namespace Aether {
// The fall fixes the timescale. The ring response is fictional, never a
// grant of hydro power. Store observations, not a second crystal or plot.
struct FallStudy {
    static constexpr std::array<const char*,3> bands{"slow","even","quick"};
    static constexpr std::array<int,3> period{640,256,128};
    std::array<int,3> echo{}; // millijoules returned to the probe and damped
    unsigned missed=0;
    bool learned=false;
    int doses=0;
    double liftJ=0,lossJ=0;
    static bool action(std::string_view c){
        return c=="pulse slow"||c=="pulse even"||c=="pulse quick"||
            c=="sketch slow"||c=="sketch even"||c=="sketch quick"||c=="dew stitch";
    }
    static int index(std::string_view c){
        for(int i=0;i<3;++i)if(c.ends_with(bands[i]))return i;
        return -1;
    }
    bool complete()const{return echo[0]&&echo[1]&&echo[2];}
    int strongest()const{return int(std::max_element(echo.begin(),echo.end())-echo.begin());}
    static int interval(Id seed,Id socket,const Works& w){
        if(w.inlet<0||w.tail<=w.inlet||w.tail>=65536||w.fallMm<100||w.fallMm>12000)return 0;
        const Id rock=channel(seed,socket,0x72696e6700000000ULL+(Id(w.inlet)<<16)+Id(w.tail));
        return int(std::lround(1000.*std::sqrt(.002*w.fallMm/9.80665)))+int(rock%17)-8;
    }
    int sample(int band,int ms){
        // One second at 2 W. The unreturned pulse disperses in water,
        // the pickup dissipates its share in a resistive termination.
        const double delta=(period[band]-ms)/100.;
        echo[band]=int(std::lround(1600./(1.+delta*delta)));
        lossJ+=2;
        return echo[band];
    }
    bool irrigate(Works& w,Outing& site,const Custody& stock,Id elapsed){
        if(!learned||w.headerMl<100||w.gardenMl||!w.balanced()||!site.habitat||
           !site.nutrients||site.plot.World!=stock.graph.World)return false;
        auto station=w;
        auto lot=site;
        auto pack=stock;
        // Header and tail have 1 m² cross section. The existing bed is
        // 20 cm above the tail. Account for the head lost at both ends.
        const double head=(w.fallMm-30)*.001+(w.headerMl-50-w.basinMl)*1.e-6;
        const double work=.1*9.80665*(.2-head);
        if(!std::isfinite(work)||work>4.)return false;
        station.headerMl-=100;
        station.gardenMl+=100;
        if(station.propose("water garden",lot,pack,false,elapsed)!=0||!station.balanced()||
           station.gardenMl||station.rootMl!=w.rootMl+100||lot.plot.VolumeCm3!=site.plot.VolumeCm3+2)
            return false;
        w=station;site=lot;
        liftJ+=work;lossJ+=4.-work;++doses;
        return true;
    }
    std::string leaf(const Works& w,const Outing& site)const{
        if(!w.divertedMl)return {};
        std::ostringstream out;
        out<<"Rings beneath the fall   /   "<<w.fallMm<<" mm of fall\n";
        if(!echo[0]&&!echo[1]&&!echo[2])
            out<<"A second ring runs upstream. Equip the staff and try pulse slow, even and quick.\n";
        else{
            out<<"Observed   ·   2 J per pulse   ·   bars relative to strongest\n";
            for(int i=0;i<3;++i){
                out<<bands[i]<<"   "<<period[i]<<" ms  ";
                if(echo[i]){
                    for(int j=0;j<10;++j)out<<(j*echo[strongest()]<10*echo[i]?"▰":"·");
                    out<<"  "<<echo[i]<<" mJ returned";
                    if(missed&(1u<<i))out<<"  × ruled out";
                }else out<<"··········  unmeasured";
                out<<'\n';
            }
            if(!complete())out<<"Equip and pulse the missing bands. Wait one second between them.\n";
            else if(!learned)out<<"Hypothesis   ·   The strongest echo can guide a drop. Sketch slow, even or quick.\n";
            else out<<"Dew Stitch I   ·   "<<bands[strongest()]<<"   ·   4 J and 100 mL per root dose\n";
        }
        out<<"Header "<<w.headerMl<<" mL   ·   roots "<<w.rootMl<<" mL   ·   shoot "<<site.plot.VolumeCm3
           <<" cm³   ·   nutrients "<<site.nutrients<<"\n";
        if(learned)out<<"Study balance   ·   "<<doses<<(doses==1?" dose":" doses")<<"   ·   head change "<<liftJ<<" J   ·   heat "<<lossJ<<" J\n";
        return out.str();
    }
};
}
