#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Confluence {
// One owner per generated channel. A non-consumptive runner intercepts
// part of a single second of baseflow and returns all of it downstream
// in that step. No lateral catchment, storm uplift or previous interval
// is spendable. An unregistered course cannot supply a load.
struct Stroke {
    int inlet=-1,tail=-1,millilitres=0,dropMm=0;
    double grossJ()const{return millilitres*.001*9.80665*(dropMm*.001);}
    bool valid()const{return inlet>=0&&tail>inlet&&tail<65536&&millilitres>0&&millilitres<=15000&&
        dropMm>0&&dropMm<=12000&&millilitres==int(std::ceil(34.e6/(9.80665*dropMm*.8)))&&grossJ()*.8>=34.;}
};
class RunOfRiver {
    int end=0,baseMl=0;
    std::uint64_t lastMs=0,withdrawn=0,returned=0;
    bool busy=false;
public:
    RunOfRiver()=default;
    RunOfRiver(const RunOfRiver&)=delete;
    RunOfRiver& operator=(const RunOfRiver&)=delete;
    // Only the world builder supplies the connected drainage fit.
    template<class Budget>
    explicit RunOfRiver(const Budget& q){
        if(!(q.AreaM2>0&&std::isfinite(q.AreaM2)&&q.Spring>0&&q.Spring<=q.Rate&&q.Rate<=10)||
           q.End<2||q.End>65535||q.Supply.size()!=std::size_t(q.End)*Budget::Subdivisions||
           q.Supply.front()!=q.Spring||q.Supply.back()!=q.Rate)return;
        for(double rate:q.Supply)if(!(rate>=q.Spring&&rate<=q.Rate))return;
        end=q.End;baseMl=int(std::floor(q.Spring*1e6));
    }
    int sections()const{return end;}
    int base()const{return baseMl;}
    auto takenMl()const{return withdrawn;}
    auto tailMl()const{return returned;}
    // At most 10% of the spring and 15 L/s. Reserve the rest in channel.
    // Round down measured fall and round up the requested volume.
    Stroke propose(int inlet,int tail,double fallM)const{
        if(inlet<0||tail<=inlet||tail>=end||!(fallM>=.001&&fallM<=12.))return {};
        const int mm=int(std::floor(1000.*fallM));
        const int ml=int(std::ceil(34.e6/(9.80665*mm*.8)));
        Stroke s{inlet,tail,ml,mm};
        return s.valid()&&ml<=baseMl/10?s:Stroke{};
    }
    enum class Route { Return, Store };
    template<class Receiver>
    bool turn(std::uint64_t nowMs,Stroke s,Receiver accept,Route route=Route::Return){
        if(busy||nowMs<lastMs||nowMs-lastMs<1000||!s.valid()||s.tail>=end||
           s.millilitres>baseMl/10||
           withdrawn>UINT64_MAX-std::uint64_t(s.millilitres))return false;
        busy=true;
        const bool paid=accept(s);
        busy=false;
        if(!paid)return false;
        lastMs=nowMs;withdrawn+=s.millilitres;
        if(route==Route::Return)returned+=s.millilitres;
        return true;
    }
};
}
