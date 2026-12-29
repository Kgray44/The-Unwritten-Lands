#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
namespace Aether {
// Captures accepted DC work only. Gaps between operations are not samples.
// Rates use actual solver seconds, including a clipped final discharge.
struct Probes {
    struct Pair {
        double seconds=0,inW=0,outW=0;
        bool charging=false,shared=false;
    };
    std::array<Pair,32> samples{};
    int count=0;
    void record(double seconds,double sourceJ,double sinkJ,bool charging,bool shared=false){
        if(!(seconds>0&&seconds<=1&&sourceJ>0&&sinkJ>=0&&sinkJ<=sourceJ+1e-7)||
           !std::isfinite(sourceJ/seconds)||!std::isfinite(sinkJ/seconds))return;
        if(count==32){
            std::move(samples.begin()+1,samples.end(),samples.begin());
            --count;
        }
        samples[count++]={seconds,sourceJ/seconds,sinkJ/seconds,charging,shared};
    }
    struct Window {
        std::array<Pair,32> rows{};
        int count=0,trigger=-1;
        double seconds=0,maximum=0;
    };
    Window read(double span,bool trigger)const{
        Window view;
        if(!(span>0&&span<=32))return view;
        int last=count;
        if(trigger){
            while(last>=2&&(samples[last-1].charging||!samples[last-2].charging))--last;
            if(last<2)return view;
            last=std::min(count,last+int(span/2));
        }
        int first=last;
        while(first&&view.seconds<span)view.seconds+=samples[--first].seconds;
        for(int i=first;i<last;++i){
            auto p=samples[i];
            if(i&&samples[i-1].charging&&!p.charging)view.trigger=view.count;
            view.maximum=std::max({view.maximum,p.inW,p.outW});
            view.rows[view.count++]=p;
        }
        return view;
    }
};
}
