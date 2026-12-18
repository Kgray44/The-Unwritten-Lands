#pragma once
#include "WildEcology.h"

namespace Wilds
{
// Coordinates in cm relative to a surveyed home. The host clock and member
// identity alone select the current leg, even after a long absence.
inline double PathUnit(uint32_t key,int64_t step,uint32_t salt)
{
    return Unit(key^Scramble(uint32_t(step)+salt));
}

inline double ThrushHeight(double length)
{
    return std::clamp(.20*length,125.,275.);
}

struct Passage
{
    double Along,Across,Height;
};

inline Passage Seabird(uint32_t key,int index,double now)
{
    constexpr double Pi=3.141592653589793;
    const double seed=Unit(key);
    const double bird=Unit(Member(key,index));
    const double t=now-index*.39-.19*bird;
    // Different groups encounter crosswinds at different instants.
    // Smooth timing drift keeps turnarounds from sharing a metronome.
    const double clock=t/(19.+4.*seed)+7.*seed+.071*std::sin(.087*t+31.*seed);
    const auto leg=int64_t(std::floor(clock));
    const double u=clock-double(leg);
    const double sign=leg%2 ? -1. : 1.;
    const auto end=[&](int64_t k){return 3200.+4150.*PathUnit(key,k,751u);};
    const double a=end(leg),b=end(leg+1);
    const double lane=(index%2 ? 1. : -1.)*(1.+index*.48);
    // Successive headlands get different turning distances and offshore
    // excursions. Cross-shore velocity carries through the bank at each end.
    const double phase=Pi*u;
    const double along=sign*(a-(a+b)*(.5-.5*std::cos(phase)));
    // A flock can bank inland or out to sea at either headland. Compare
    // successive cues so persistent circling needs a whole run of rising
    // or falling values. All birds use the same cues with their own lag.
    const double cue=PathUnit(key,leg,1831u);
    const double bank=cue>PathUnit(key,leg-1,1831u) ? 1. : -1.;
    const double next=PathUnit(key,leg+1,1831u)>cue ? 1. : -1.;
    // Opposite banks give an S-shaped flight. sin(u)*cos(u) and sin(u)
    // have the same departure tangent. At arrival use the next bank's
    // tangent, keeping velocity continuous across the shared waypoint.
    const double cross=sign*bank*std::sin(phase)*(bank==next ? 1. : std::cos(phase));
    const double swell=std::sin(.117*t+19.*seed);
    const double swing=1890.+520.*PathUnit(key,leg,317u);
    // Approach different stretches of shore or stay well offshore on
    // the next pass. Smooth the offset across two successive headlands.
    const auto offshore=[&](int64_t k){return -1590.-2160.*PathUnit(key,k,957u);};
    const double track=Coast::Mix(offshore(leg),offshore(leg+1),Ramp(0.,1.,u));
    const double across=track+cross*(2100.+(swing-2100.)*cross*cross)
        +540.*swell+lane*114.+92.*std::sin(.49*t+bird*6.);
    return {along+64.*std::sin(.39*t+bird*6.),across,
        236.*std::sin(.274*t+seed*17.)+160.*swell+lane*57.+43.*std::cos(.63*t+bird*6.)};
}

// Extend only through connected wet cross sections. The survey already
// checks +/-59 cm. Reserve space for nose, tail and the startle response.
template<class Water>
inline int SwimReach(int direction,Water wet)
{
    int edge=59;
    for (int i=1;i<=25;++i)
    {
        const int x=direction*(59+24*i);
        if (!wet(x,0) || !wet(x,-36) || !wet(x,36)) break;
        edge+=24;
    }
    return edge-34;
}

struct Drift
{
    double Along,Across,Travel;
};

// Yaw from the surveyed downstream axis. A feeding trout holds into
// local flow. In transit steer along the actual swim path in either
// direction, including when the local velocity points across the pool.
inline double SwimYaw(double along,double across,double travel,int index)
{
    const double weight=std::abs(travel);
    const double direction=travel>0. ? 1. : -1.;
    // Interpolate the angle rather than a vector through zero. Keep
    // the same turn side through small changes in a head-on current.
    constexpr double Pi=3.141592653589793;
    double from=std::atan2(-across*direction,-along*direction);
    if (index==1 && from< -2.48) from+=2.*Pi;
    if (index!=1 && from>2.48) from-=2.*Pi;
    return (direction<0. ? Pi : 0.)+from*(1.-weight);
}

inline Drift Swim(uint32_t key,int index,double now,double up,double down)
{
    const uint32_t id=Member(key,index);
    const double seed=Unit(id);
    // Long, deep reaches allow longer journeys, not faster fish. Retain
    // a short clock for pools, and pay for distance on open runs.
    const double period=8.6+2.3*seed+.005*std::max(0.,up+down-530.);
    const double clock=now/period+9.*seed;
    const auto n=int64_t(std::floor(clock));
    const double t=clock-double(n);
    const auto stop=[&](int64_t k)
    {
        const double r=PathUnit(id,k,41u);
        // Hold in a feeding pocket, move to a nearby one or make a
        // longer run against or with the flow. Each fish decides separately.
        // The wider of the two validated reaches offers more feeding
        // locations. Do not force a reversal on every decision.
        const double bias=(down+80.)/(up+down+160.);
        const bool toward=PathUnit(id,k,713u)<bias;
        return (toward ? down : -up)*(.06+.92*r);
    };
    const double from=stop(n),to=stop(n+1);
    // Cubic easing peaks at 1.5 times mean speed. Start earlier and
    // settle later for long crossings. Keep time to face the current.
    const double transit=1.5*std::abs(to-from)/(180.*period);
    const double wake=std::min(.04+.3*PathUnit(id,n,251u),.5*(1.-transit));
    const double settle=std::max(.8+.18*PathUnit(id,n,773u),wake+transit);
    const double run=Ramp(wake,settle,t);
    const double turn=std::copysign(Ramp(10.,48.,std::abs(to-from)),to-from)*
        Ramp(wake-.04,wake+.09,t)*(1.-Ramp(settle-.10,settle,t));
    return {Coast::Mix(from,to,run)+2.*std::sin(1.68*now+seed*17.),
        14.*(index-1)+3.5*std::sin(.76*now+seed*23.),turn};
}
}
