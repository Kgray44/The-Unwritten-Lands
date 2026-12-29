#pragma once
#include "../Artisan/MaterialChoice.h"
#include <sstream>
#include <string>
#include <algorithm>
#include <cmath>
namespace Aether {
// Fictional bench coupons. No coupon is an inventory grant. Response
// factors are game calibration, never inferred from real species data.
struct Coupon {
    struct Wood {
        const char* name;
        double density,alongGPa,damping,precision,response,water,stability;
    };
    static constexpr Wood woods[]={
        {"cherry",600,10,.15,1,.8,.8,.8},{"ash",550,11,.1,.8,1,.7,.75},
        {"willow",480,8,.25,.75,.8,1,.7},{"oak",700,14,.3,.8,.6,.7,1},
        {"maple",630,12,.12,.93,.93,.93,.93},{"birch",530,9,.2,.85,.9,.8,.85},
        {"yew",680,13,.2,.8,.7,.8,.95}};
    struct Stone {const char* name;int watts;double efficiency;};
    static constexpr Stone stones[]={
        {"natural",15,.9},{"lightning",60,.68},{"mineral",12,.94},
        {"gem",8,.98},{"fossil",4,.99},{"glass",25,.74},
        {"shed",3,.92},{"grown",18,.89},{"composite",35,.82}};
    int watts=0;
    double useful=0,loss=0,stiffness=0;
    std::int64_t grams=0;
    bool read(const std::string& args){
        std::string species,core,band,history,extra;
        int angle=0,request=0;
        std::istringstream input(args);
        if(!(input>>species>>core>>band>>history>>angle>>request)||input>>extra||
            request<1||request>60||(history!="fresh"&&history!="ancient"&&history!="struck"))return false;
        for(const auto& wood:woods)if(species==wood.name)
            for(const auto& stone:stones)if(core==stone.name){
                Artisan::MaterialProperties p{Artisan::Family::Timber,wood.density,
                    wood.alongGPa*1e9,wood.alongGPa*1e8,.7,wood.damping};
                auto comparison=Artisan::CompareOrientation(p,angle);
                auto mass=Artisan::MaterialMass(p,.0012,0);
                if(!comparison.Valid||!mass.Valid)return false;
                const double gain=band=="light"?wood.precision:band=="air"?wood.response:
                    band=="water"?wood.water:band=="hold"?wood.stability:band=="coil"?.75:0.;
                if(!gain)return false;
                double path=gain;
                if(history=="ancient"&&band=="hold")path=std::min(1.,gain+.15);
                if(history=="struck")path=band=="coil"?1.:gain*.7;
                grams=mass.DryGrams;stiffness=comparison.EffectivePa;
                watts=std::min(request,stone.watts);
                useful=watts*stone.efficiency*path*std::sqrt(stiffness/p.AlongPa);
                loss=watts-useful;
                return true;
            }
        return false;
    }
    std::string report()const{
        std::ostringstream out;
        out<<grams<<" g, "<<stiffness*1e-9<<" GPa, admitted "<<watts
           <<" W for 1 s, receiver "<<useful<<" J, loss "<<loss<<" J";
        return out.str();
    }
};
}
