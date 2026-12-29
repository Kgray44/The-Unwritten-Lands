#pragma once
#include "../Engineering/StorageDC.h"
#include "Probes.h"
#include "../Artisan/Cultivation.h"

namespace Aether {
// Two poles and a measured pair of standard leads. The same physical cell
// powers the test lamp, bell and observatory. No second spendable balance.
struct Circuit {
    Ingenuity::Forge::Copper::PackDC cell;
    Probes probes;
    int separationCm=250,cutCm=250;
    bool contact=true,meter=true;
    double turns=13.6/3.,lastA=0,heat=0,light=0,input=0;
    std::optional<double> amps()const{
        return meter?std::optional<double>(lastA):std::nullopt;
    }
    int transfer(bool drive){
        using namespace Ingenuity::Forge::Copper;
        if(!contact||separationCm<10||separationCm>cutCm||cutCm>500||cell.Tripped)return -1;
        const double lead=OhmsPerM(Grade::Standard)*cutCm*.01;
        const std::array<Branch,4> edges{{{0,1,PackDC::Ohms},{2,3,drive?ArmatureOhm:LampOhm},
            {0,2,lead},{1,3,lead}}};
        StorageDC dc;
        if(!dc.Build(4,edges,0,drive?1:-1))return -1;
        const auto proposal=dc.Propose(cell,1.,drive?turns:0.,100.);
        if(!proposal||std::abs(proposal->BalanceJ())>1e-7)return -1;
        const auto& r=*proposal;
        if(!r.After.Tripped&&((drive&&r.StoredChangeJ<=0)||(!drive&&r.Joules[1]<=0)))return -1;
        const double useful=drive?0.:r.Joules[1];
        const int cost=int(std::ceil(r.ShaftJ-1e-10));
        // Staff quantization goes to the winding. Include conversion and
        // lead losses once, excluding work already booked to the lamp.
        heat+=cost-r.StoredChangeJ-useful;
        if(meter)probes.record(r.Seconds,drive?r.ShaftJ:-r.StoredChangeJ,
            drive?r.StoredChangeJ:useful,drive);
        light+=useful;input+=cost;cell=r.After;lastA=r.Amps[0];
        return cost;
    }
};
}
