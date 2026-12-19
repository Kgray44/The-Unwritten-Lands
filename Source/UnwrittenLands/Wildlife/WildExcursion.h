#pragma once
#include "WildBark.h"
#include "RabbitFlight.h"
#include <optional>

namespace Wilds::Excursion
{
// All distances in centimetres. The original seat and resident key
// remain immutable, even when the animal is gripping a different tree.
constexpr double HomeRadius=910.,MinPair=315.,MaxPair=755.;
enum Phase : uint8_t { Descend, Drop, Bound, Ascend };

inline bool Pair(double separation,double fromHome)
{
    return separation>=MinPair && separation<=MaxPair && fromHome>=0. && fromHome<=HomeRadius;
}

// On arrival scramble through a second, higher grip instead of settling
// just above the roots. The same path must permit a later descent.
inline std::optional<Bark::Hold> Recovery(Bark::Hold low)
{
    for (double z:{106.,94.})
        for (double turn:{0.,.48,-.48,.96,-.96})
        {
            const Bark::Hold high{low.Angle+turn,z};
            if (Bark::ClearPath(low,high) && Bark::ClearPath(high,low)) return high;
        }
    return {};
}

// A committed exit and return use the same lower grip. It must have a
// clean line to a higher escape grip as well as to the current position.
inline std::optional<Bark::Hold> Portal(double front,std::optional<Bark::Hold> here={})
{
    for (int i=0;i<11;++i)
    {
        const double angle=front+(i%2?1.:-1.)*((i+1)/2)*.19;
        const Bark::Hold low{std::remainder(angle,Bark::Circle),56.};
        if (!Bark::Clear(low) || (here && (!Bark::ClearPath(*here,low) || !Bark::ClearPath(low,*here)))) continue;
        if (Recovery(low)) return low;
    }
    return {};
}

struct Arc
{
    double Travel,Lift,Effort;
};
inline Arc At(double elapsed,double duration,double height)
{
    const double u=std::clamp(elapsed/std::max(.01,duration),0.,1.);
    const double lift=4.*u*(1.-u);
    return {u*u*(3.-2.*u),height*lift,lift};
}

// Never trade one player's safety for another's. These offsets describe
// nearby feet, not view rays. A perpendicular dodge is preferable to
// crossing a visitor when neither tree has a safe direct route.
template<class People>
double Merit(Hare::XY step,const People& people)
{
    if (step.Size2()<1.) return -1.;
    const auto d=step.Unit();
    if (!Hare::Away(people,d)) return -1.;
    double least=1.;
    for (const auto& p:people)
        least=std::min(least,-d.Dot(p.Unit()));
    return 1.+least;
}
inline bool SurveyDue(std::uint32_t key,std::uint32_t attempt,double activity,bool alarm,bool careful)
{
    return !alarm && !careful && activity>=.18 &&
        (!attempt || (attempt+Scramble(key))%3u==0u);
}

// Both ends are real trees, except on a short feeding loop whose far end
// is just a patch of ground. Never turn the patch into a phantom grip.
template<class People>
int Flight(Hare::XY home,Hare::XY next,const People& people,bool returning,bool loop)
{
    const double a=Merit(home,people);
    const double b=loop?-1.:Merit(next,people);
    if (a<0. && b<0.) return 0;
    if (a<0.) return 1;
    if (b<0.) return -1;
    const double rank=a-b+(std::sqrt(next.Size2())-std::sqrt(home.Size2()))*.001;
    return std::abs(rank)<.09 ? (returning?-1:1) : rank>0.?-1:1;
}

// A small patch straddling a triangle seam can carry the front paws
// on the way out and leave the rear paws unsupported on return. Fit both
// directions at one station. Offsets are centimetres along the proposed run.
template<class CanPlant>
std::optional<double> Pad(CanPlant fits)
{
    for (const double shift:{0.,12.,22.})
        if (fits(shift,false) && fits(shift,true)) return shift;
    return {};
}

// A failed probe is not a feeding pause. A continuing alarm must
// respect its retry deadline unless a previously unavailable route opens.
inline bool RetryDue(double now,double deadline,bool fresh,std::uint32_t before,std::uint32_t available)
{
    return now>=deadline || fresh || (available & ~before)!=0;
}

inline double Step(double remaining,bool fleeing,double seed)
{
    const double target=fleeing?59.:34.+17.*seed;
    return remaining<=target*1.23?remaining:std::min(target,remaining*.71);
}
}
