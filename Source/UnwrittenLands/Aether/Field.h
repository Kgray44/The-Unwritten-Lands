#pragma once
#include "../Kestrel/LivingAir.h"
#include <string>

namespace Aether {
struct Flow { double debit=0, useful=0, heat=0; };
inline Flow convert(double joules,double capW,double efficiency,double seconds,double roomJ){
    for(double v:{joules,capW,efficiency,seconds,roomJ})
        if(!std::isfinite(v)||v<0||v>1e12)return {};
    if(efficiency<=0||efficiency>1)return {};
    const double debit=std::min({joules,capW*seconds,roomJ/efficiency});
    return {debit,debit*efficiency,debit*(1-efficiency)};
}

// One shared field and one interval, even with multiple collectors.
// Mill practice uses integral joules in fixed ten-second windows.
struct Mill {
    int field=1200,buffer=0,heat=0,lighting=0;
    bool connected=true,jammed=false;
    std::uint64_t freeAt=0;
    int run(int& core,std::uint64_t now){
        if(now<freeAt||now>10000000000000ULL||&core==&field||&core==&buffer||&core==&lighting||&core==&heat)return 0;
        if(jammed||field<150||core<0||core>600||buffer<0||buffer>600)return 0;
        const int budget=std::min(600,field);
        auto charge=convert(budget-150,connected?35:0,.8,10,600-core);
        const int credit=int(charge.useful);
        const int draw=(5*credit+3)/4;
        const int retained=std::min(600-buffer,budget-150-draw);
        const int input=150+draw+retained;
        lighting+=150;core+=credit;heat+=draw-credit;buffer+=retained;field-=input;
        freeAt=now+10;
        return input;
    }
};
struct Pattern {
    std::string name="Autumn";
    int radius=12,duration=4,spin=1,revision=1;
    bool valid()const{
        return !name.empty()&&name.size()<=24&&name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_-")==std::string::npos&&
            radius>=1&&radius<=24&&duration>=1&&duration<=12&&(spin==1||spin==-1)&&radius*duration<=144;
    }
    double front(double age)const{
        return valid()&&std::isfinite(age)?radius*std::clamp(age/duration,0.,1.):0.;
    }
};
struct Air {
    Pattern draft,copy,pulse;
    std::string kind;
    int left=0,life=0,bearing=0;
    bool shared=false,anchored=false;
    int power() const{return kind=="tempest"?30:kind=="whisper"?1:10;}
    bool start(const std::string& name,int& core){
        if(left||!draft.valid())return false;
        const bool column=name=="updraft"||name=="fairwind";
        const int duration=column?20:name=="autumn"?draft.duration:6;
        const int watts=name=="tempest"?30:name=="whisper"?1:10;
        if(core<duration*watts)return false;
        kind=name;life=left=duration;pulse=draft;anchored=column;
        if(anchored)core-=duration*watts;
        return true;
    }
    void settle(std::uint64_t seconds,int& core){
        const int interval=int(std::min<std::uint64_t>(seconds,left));
        if(!anchored){
            core-=std::min(core,interval*power());
            if(!core)left=0;
        }
        left=std::max(0,left-interval);
    }
    Kestrel::AirResult sample(Kestrel::AirFacts facts,Kestrel::Vec p,bool current,double fraction=0)const{
        if(!(fraction>=0&&fraction<1))return {};
        const double age=life-left+fraction;
        if(left&&anchored&&kind=="updraft"){
            if(facts.Seconds+1e-9<age)return {};
            Kestrel::Thermal column{71,{0,0,0},{},std::max(0.,facts.Seconds-age),double(life),10,40,4};
            facts.Heating=facts.Exposure;
            return Kestrel::SampleAir(facts,p,current,{&column,1});
        }
        auto out=Kestrel::SampleAir(facts,p,current,{});
        if(!out.Valid||!left)return out;
        const auto radius=std::hypot(p.x,p.y);
        const auto envelope=facts.Exposure*std::sin(Kestrel::Pi*age/life)*std::max(0.,1.-std::abs(p.z)/30.);
        const double gain=envelope*std::max(0.,1.-radius/15.);
        if(kind=="fairwind"){
            const double yaw=bearing*Kestrel::Pi/180.;
            out.Wind=out.Wind+Kestrel::Vec{std::cos(yaw),std::sin(yaw),0}*(2*gain);
        }else if(kind=="autumn"){
            const double band=std::max(0.,1.-std::abs(radius-pulse.front(age))/2.);
            const double x=radius?p.x/radius:1.,y=radius?p.y/radius:0.;
            out.Wind=out.Wind+Kestrel::Vec{x+y*pulse.spin,y-x*pulse.spin,.4}*(band*envelope);
        }else if(kind=="still")out.Wind=out.Wind*(1-gain);
        else if(kind=="cushion")out.Wind.z+=3*gain;
        else if(kind=="vortex")out.Wind=out.Wind+Kestrel::Vec{-p.y,p.x,0}*(.5*gain);
        else out.Wind.x+=gain*(kind=="whisper"?.3:kind=="gust"?5:kind=="tailwind"?2:8);
        return out;
    }
};
}
