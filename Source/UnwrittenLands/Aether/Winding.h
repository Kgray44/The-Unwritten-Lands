#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace Aether {
// Fictional calibration for an isolated bench excitation. Probe readings
// are watts over one driven cycle. Measurement never changes stored charge.
struct Winding {
    bool wet=false,cracked=false,loose=false;
    int stage=0;
    struct Trace {
        std::array<double,32> input{},output{};
        double phase=0;
        int falling=-1;
    };
    Trace sample(double demand)const{
        Trace t;
        if(!std::isfinite(demand)||demand<0||demand>60)return t;
        constexpr double tau=6.283185307179586;
        t.phase=loose?45.:0.;
        for(int i=0;i<32;i++){
            const double a=tau*i/32.;
            t.input[i]=demand*(.5+.5*std::sin(a));
            t.output[i]=wet||cracked?0.:demand*(loose?.35:1.)*(.5+.5*std::sin(a-tau*t.phase/360));
            if(i&&t.output[i-1]>=demand*.25&&t.output[i]<demand*.25)t.falling=i;
        }
        return t;
    }
    const char* fault() const{
        if(wet)return "Wet shaft. Use dry shaft.";
        if(cracked)return "Cracked brass seat. Use replace.";
        if(loose)return "Loose winding. Use tighten.";
        return nullptr;
    }
    bool change(const std::string& c){
        if(c=="wet"||c=="dry shaft")wet=c=="wet";
        else if(c=="crack"||c=="replace")cracked=c=="crack";
        else if(c=="loosen"||c=="tighten")loose=c=="loosen";
        else return false;
        return true;
    }
};
}
