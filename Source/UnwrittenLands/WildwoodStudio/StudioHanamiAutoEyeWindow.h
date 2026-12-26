#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::AutoEye {
inline constexpr unsigned Count=12;
inline constexpr double MinSpacing=.15,MinSpan=1.65,ExposureRatio=1.10,LuminanceRatio=1.20;
struct Observation {std::uint64_t Eye=0,Scene=0;double Time=0.,Exposure=0.,Luminance=0.,RawMid=0.;};
struct Result {double Exposure=0.,Luminance=0.,RawMid=0.,EV=0.,ExposureSpread=0.,LuminanceSpread=0.,RawSpread=0.;std::uint64_t FirstScene=0,LastScene=0;};
struct Window {
    std::array<Observation,Count> Values{};unsigned Size=0;
    void Reset(){Size=0;}
    bool Add(const Observation& s){
        if(!s.Eye||!s.Scene||s.Scene>s.Eye||s.Eye-s.Scene>10||!std::isfinite(s.Time+s.Exposure+s.Luminance+s.RawMid)||
           s.Exposure<=0.||s.Luminance<=0.||s.RawMid<=0.)return false;
        if(Size){const auto& last=Values[Size-1];if(s.Time-last.Time<MinSpacing||s.Eye<=last.Eye||s.Scene<=last.Scene)return false;}
        if(Size==Count){for(unsigned i=1;i<Count;++i)Values[i-1]=Values[i];--Size;}Values[Size++]=s;return true;
    }
    bool Measure(double q,double extended,Result& out)const{
        if(Size!=Count||Values.back().Time-Values.front().Time<MinSpan-1.e-6||!std::isfinite(q+extended)||q<=0.||(extended!=0.&&extended!=1.))return false;
        std::array<double,Count> gain{},lum{},raw{};
        for(unsigned i=0;i<Count;++i){gain[i]=Values[i].Exposure;lum[i]=Values[i].Luminance;raw[i]=Values[i].RawMid;}
        for(auto* a:{&gain,&lum,&raw})std::sort(a->begin(),a->end());
        const auto ratio=[](const auto& a){return a[10]/a[1];};
        const auto mid=[](const auto& a){return .5*(a[5]+a[6]);};
        const double E=mid(gain),Lmax=extended>0.? .78/std::max(q,.01):1.;
        const double ev=std::log2(1./(E*Lmax));
        if(!std::isfinite(ev))return false;
        out={E,mid(lum),mid(raw),ev,ratio(gain),ratio(lum),ratio(raw),Values.front().Scene,Values.back().Scene};return true;
    }
    bool Settled(double q,double extended,Result& out)const{
        Result Measured;
        if(!Measure(q,extended,Measured)||Measured.ExposureSpread>ExposureRatio||Measured.LuminanceSpread>LuminanceRatio||Measured.RawSpread>LuminanceRatio||Measured.EV< -10.||Measured.EV>16.)return false;
        out=Measured;return true;
    }
};
}
