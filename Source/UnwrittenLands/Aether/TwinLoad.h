#pragma once
#include "Custody.h"
#include "Receiver.h"
#include <sstream>
#include <string_view>

namespace Aether {
// Existing regulator, PackDC, lead pair and removable core. No energy
// reserve here. Counters describe only this docking session's accepted work.
struct TwinLoad {
    bool joined=false,lamp=true,slow=false,skew=false;
    int added=0;
    double spent=0,lit=0,lost=0;
    static bool action(std::string_view op){
        return op=="dock pair"||op=="trim coil"||op=="raise coil"||op=="turn coil"||
            op=="align coil"||op=="open lamp"||op=="close lamp"||op=="release pair";
    }
    bool adjust(std::string_view op){
        if(op=="trim coil")slow=true;
        else if(op=="raise coil")slow=false;
        else if(op=="turn coil")skew=true;
        else if(op=="align coil")skew=false;
        else if(op=="open lamp")lamp=false;
        else if(op=="close lamp")lamp=true;
        else return false;
        return true;
    }
    double resistance()const{return slow?29.:14.5;}
    double efficiency()const{return skew?.4:.8;}
    bool active(double stored,int core,int peak,bool sensor,bool jam)const{
        return joined&&!lamp&&sensor&&!jam&&core<600&&peak>=(slow?5:10)&&
            stored*resistance()*efficiency()/(resistance()+Ingenuity::Forge::Copper::PackDC::Ohms)>=1.;
    }
    // One proposal solves both branches against the same internal resistance.
    // Coil input limited by ohms. Fictional coupling is 80% aligned, 40%
    // turned. Whole-joule core acceptance and remaining losses go to heat.
    bool settle(Circuit& circuit,int& charge,int cm,int peak,bool sensor,bool jam,Id seconds){
        using namespace Ingenuity::Forge::Copper;
        if(!joined||!circuit.contact||cm<10||cm>500||charge<0||charge>600||
           !(circuit.cell.StoredJ>=0&&circuit.cell.StoredJ<=300)||circuit.cell.Tripped)return false;
        auto dc=circuit;
        if(seconds)dc.lastA=0;
        auto record=*this;
        int core=charge;
        const double wire=OhmsPerM(Grade::Standard)*5.;
        const std::array<Branch,5> edges{{{0,1,PackDC::Ohms},{2,3,LampOhm},
            {0,2,wire},{1,3,wire},{0,1,resistance()}}};
        StorageDC net;
        if(!net.Build(4,edges,0))return false;
        for(int i=0;seconds&&dc.cell.StoredJ>0;++i,--seconds){
            // Minimum active load exceeds 4 W. A 300 J pack cannot
            // drive 80 full intervals without fresh mechanical input.
            if(i>=80)return false;
            bool on=sensor&&!jam&&core<600&&peak>=(slow?5:10);
            if(!on&&!lamp)break;
            auto propose=[&]{return net.Propose(dc.cell,1.,0.,0.,(lamp?0:2)|(on?0:16));};
            auto pulse=propose();
            if(!pulse)return false;
            const int accept=std::min(600-core,int(std::floor(pulse->Joules[4]*efficiency())));
            if(on&&!accept){
                if(!lamp)break;
                on=false;pulse=propose();
            }
            if(!pulse||pulse->After.Tripped||std::abs(pulse->BalanceJ())>1.e-7)return false;
            const double draw=-pulse->StoredChangeJ,light=pulse->Joules[1];
            const double heat=draw-light-accept;
            if(!(draw>0&&heat>=0&&light>=0))return false;
            dc.cell=pulse->After;dc.lastA=pulse->Amps[0];
            dc.heat+=heat;dc.light+=light;core+=accept;
            record.spent+=draw;record.lit+=light;record.lost+=heat;record.added+=accept;
            if(dc.meter&&sensor)dc.probes.record(pulse->Seconds,draw,light+accept,false,true);
        }
        circuit=dc;charge=core;*this=record;return true;
    }
    std::string page(const Circuit& dc,int core,int cm,int peak,bool sensor,bool jam)const{
        if(!joined)return "Stow a fitted staff, fit wheel, lay pair, then dock pair at the brass.";
        auto state=*this;auto copy=dc;int next=core;
        std::ostringstream out;
        out<<"Mill regulator · #41 at #48 · "<<core<<" J · cell "<<dc.cell.StoredJ<<" J\n"
           <<(lamp?"Lamp connected":"Lamp isolated")<<" · "<<(slow?"5 W":"10 W")
           <<" limit · "<<(skew?"turned 40%":"aligned 80%")<<"\n";
        if(!state.settle(copy,next,cm,peak,sensor,jam,1))out<<"Open contact or breaker.";
        else if(!sensor)out<<"Probe unavailable. Coil isolated.";
        else if(jam)out<<"Brake set. Coil isolated.";
        else if(!dc.cell.StoredJ)out<<"Cell empty. Crank or run stream.";
        else if(core==600)out<<"Core full. Charging cut off.";
        else if(peak<(slow?5:10))out<<"World rate too low. Try trim coil.";
        else if(next==core)out<<"Less than one useful joule. Add charge.";
        else out<<"Next second · core +"<<next-core<<" J · lamp "<<copy.light-dc.light
                <<" J · heat "<<copy.heat-dc.heat<<" J";
        out<<"\nDelivered · "<<spent<<" J drawn = "<<added<<" J core + "<<lit<<" J lamp + "<<lost<<" J heat";
        return out.str();
    }
};
}
