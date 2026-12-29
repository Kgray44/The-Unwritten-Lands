#pragma once
#include "Afterrain.h"

namespace Aether {
// The marks describe geometry only. The movement owner must separately
// grant both endpoints and move the consenting traveller exactly once.
struct Wayfold {
    using Mark=Afterrain::Mark;
    Mark from{},to{};
    Id core=0,branch=0,revision=0;
    int grams=0,entry=0,exit=0,rate=0,wait=0,reserved=0,spent=0,returned=0,trips=0;
    bool active=false;
    double heat=0,work=0;
    static bool action(std::string_view s){
        return s=="check arch"||s=="weave arch"||s=="step through";
    }
    static int load(const Custody& stock,int body){
        if(body<30000||body>200000)return 0;
        const auto pack=Quartermaster::LoadOf(stock.graph,Custody::Maker);
        if(!pack.Valid||pack.Contents.MassGrams>15000)return 0;
        return body+int(pack.Contents.MassGrams);
    }
    double rise()const{return grams*.001*9.81*(to.z-from.z)*.01;}
    bool quote(const Afterrain& path,const Custody& stock,Id shaft,int body,int end,int watts){
        if(path.count<3||path.count>8||path.held()||(end!=0&&end!=1)||watts<3||watts>1000)return false;
        grams=load(stock,body);
        if(!grams||!stock.complete(shaft))return false;
        from=path.points[end?path.count-1:0];
        to=path.points[end?0:path.count-1];
        if(!from.valid()||!to.valid()||from.distance(to)<150)return false;
        // Fictional aperture work per direction. Follow the whole surveyed
        // route for propagation loss. Downhill braking dissipates the fall.
        double span=0;
        for(int i=1;i<path.count;++i)span+=path.points[i-1].distance(path.points[i]);
        const int open=10+int(std::ceil(.04*span));
        entry=open+int(std::ceil(std::max(0.,rise())/.8));
        exit=open+int(std::ceil(std::max(0.,-rise())/.8));
        rate=std::min(watts,15);
        wait=(entry+exit+rate-2)/(rate-1);
        reserved=entry+exit+wait;
        core=stock.core.item;branch=shaft;revision=stock.graph.Revision;
        return true;
    }
    bool intact(const Custody& stock)const{
        return active&&stock.core.item==core&&stock.graph.Revision==revision&&stock.complete(branch);
    }
    void settle(Id seconds){
        if(!active)return;
        const int n=int(std::min<Id>(seconds,wait));
        wait-=n;reserved-=n;spent+=n;heat+=n;
    }
    void deliver(){
        const int cost=trips?exit:entry;
        const double change=rise();
        reserved-=cost;spent+=cost;heat+=cost-change;work+=change;
        std::swap(from,to);
        if(++trips==2)active=false;
    }
    std::string page()const{
        if(!core)return {};
        std::ostringstream out;
        out<<"Wayfold   /   "<<grams<<" g including pack   ·   shaft #"<<branch<<"   ·   core #"<<core
           <<"\nOut "<<entry<<" J   ·   back "<<exit<<" J   ·   "<<rate<<" W limit"
           <<"   ·   "<<wait<<" s to open\n"<<reserved<<" J reserved   ·   "<<spent<<" J spent   ·   "
           <<returned<<" J returned   ·   "<<trips<<" passages\n"
           <<"Height work "<<work<<" J   ·   heat "<<heat<<" J\n";
        if(active)out<<"Stand at "<<from.x<<","<<from.y<<" cm. Step through to "<<to.x<<","<<to.y
                     <<" cm or fold arch to recover.\n";
        return out.str();
    }
};
}
