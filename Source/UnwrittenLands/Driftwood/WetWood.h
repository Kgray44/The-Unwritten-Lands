#pragma once
#include "CedarLines.h"
#include <cstdint>

// Visual only. Twelve surface samples relative to the centre keel, one
// per existing probe. No absolute world coordinates or simulation writes.
namespace Driftwood::WetWood
{
constexpr double Seconds=.1;
constexpr int Courses=13, Runs=60, Stride=Courses+1;
constexpr int Vertices=(Runs+1)*2*Stride;
inline std::uint8_t pack(bool valid,double relativeM)
{
    if (!valid || !std::isfinite(relativeM)) return 0;
    // 0 is missing or dry. Quarter centimetres from -12.25 to +51.25 cm.
    return std::uint8_t(std::clamp(std::round(400.*relativeM)+50.,1.,255.));
}
inline double heightCm(const std::uint8_t (&codes)[Contacts],int side,int n)
{
    const double station=std::clamp(double(n)*Stations/Runs-.5,0.,Stations-1.);
    const int left=std::min(int(station),Stations-2);
    const auto a=codes[left*2+side],b=codes[left*2+side+2];
    const double t=station-left;
    if ((t<1. && !a) || (t>0. && !b)) return -1000.;
    return .25*(a+(int(b)-a)*t-50.);
}
inline double rimHeightCm(const double (&levels)[Contacts],int side,int n)
{
    const double station=std::clamp(double(n)*Stations/Runs-.5,0.,Stations-1.);
    const int left=std::min(int(station),Stations-2);
    const double a=levels[left*2+side],b=levels[left*2+side+2];
    const double t=station-left;
    if ((t<1. && a<=-1000.) || (t>0. && b<=-1000.)) return -1000.;
    return a+(b-a)*t;
}
inline float soak(float last,double immersedCm,double dt)
{
    // A newly submerged surface darkens quickly. The portion just above
    // the moving contact line retains some moisture as the boat rolls.
    const double t=std::clamp((immersedCm+1.6)/2.4,0.,1.);
    const double target=t*t*(3.-2.*t);
    // The glistening surface film drains first. Absorbed moisture
    // leaves a lighter stain through the following roll.
    if (target==last) return last;
    if (!target && last<.001f) return 0.f;
    const double time=std::clamp(dt,0.,.5);
    const double rate=target>last ? 19. : last>.55f ? 2.6 : .48;
    const double next=target+(last-target)*std::exp(-rate*time);
    if (last>.55f && next<.55)
    {
        const double drained=std::log((last-target)/(.55-target))/2.6;
        return float(target+(.55-target)*std::exp(-.48*(time-drained)));
    }
    return float(next);
}
}
