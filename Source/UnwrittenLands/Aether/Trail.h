#pragma once
#include <algorithm>
#include <cmath>

namespace Aether {
// A paid field around the wearer's existing clothing. Rain that misses
// the mantle remains outdoors. Never intercept immersion or foot contact.
struct Trail {
    int seconds=0;
    bool armed=false;
    double runoff(double rain)const{
        return seconds>0&&rain>0&&rain<=1?.8*rain:0.;
    }
    struct Arrest {
        double impulse=0,heat=0;
    };
    // Reaction against a static walkable support. 500 N within the
    // observed stroke, max 30 N s. The pad can only remove velocity.
    Arrest preview(double kg,double down,double gap)const{
        if(!armed||!(kg>=25&&kg<=300&&down>=2&&down<=30&&gap>=.08&&gap<=.5))return {};
        const double impulse=std::min(30.,500.*(gap-.04)/down);
        return {impulse,impulse*(down-.5*impulse/kg)};
    }
};
}
