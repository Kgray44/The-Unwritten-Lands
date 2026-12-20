#pragma once
#include "RabbitFlight.h"
#include "WildEcology.h"

namespace Wilds::Warren
{
// Read-only ground lip in island metres. Out points back toward the
// feeding site. Key identifies the resident, TreeId the accepted parent.
struct Mouth
{
    std::uint64_t Id{},TreeId{};
    std::uint32_t Key{};
    double X{},Y{},Z{},OutX{},OutY{};
};

inline Mouth Offer(int version,std::uint32_t digest,std::uint64_t tree,std::uint32_t key,
                   double x,double y,double z,double outX,double outY)
{
    if (version!=2 || !digest || !tree || !key || !std::isfinite(x+y+z+outX+outY) ||
        std::abs(x)>512. || std::abs(y)>512. || std::abs(outX*outX+outY*outY-1.)>.0001) return {};
    // The recipient also checks its live world/recipe. Exclude frame,
    // floating-point ground height, actor address and display quality.
    const auto root=Scramble(digest^0x97b356d2u^Scramble(key)^std::uint32_t(tree>>32));
    const auto cell=[](double m){return std::uint32_t(std::lround((m+512.)*100.));};
    const auto site=Scramble(root^std::uint32_t(tree)^Scramble(cell(x))^cell(y));
    return {(std::uint64_t(root)<<32)|site,tree,key,x,y,z,outX,outY};
}

using Hare::XY;
enum class Step : std::uint8_t { Free, Approach, Enter, Wait, Leave, Retry };
struct Resident
{
    Mouth Home;
    Step Phase=Step::Free;
    double QuietUntil=0.,RetryAt=0.;
};

// Revoke occupation, not habitat identity. A re-admitted shelter
// requires a fresh threat and a newly validated route.
inline void Revoke(Resident& resident)
{
    resident.Phase=Step::Free;
    resident.QuietUntil=resident.RetryAt=0.;
}

struct Plan
{
    Step Action=Step::Free;
    XY Delta{};
};

// Seat the stump inside the checked three-metre escape run. The rear
// chamber needs clearance from the living parent's root envelope.
constexpr double Reach=1.60;
constexpr double Pocket=.52,Threshold=.55;
constexpr double QuietRadius=8.;

// Ordinary grazing must not use the low chamber as a shortcut. Favour
// different bites that still have a way back to the door. Once the
// animal is chased away it can settle elsewhere without homing.
inline XY Bite(std::uint32_t key,int i)
{
    return Hare::Browse(Unit(key),.72+.65*Unit(key+std::uint32_t(i)+1u),i);
}

struct Choices
{
    std::array<XY,8> Hops{};
    int Count=0;
};

inline Choices Graze(std::uint32_t key,XY at,XY out)
{
    Choices moves;
    const auto side=[&](XY p){return p.X*out.Y-p.Y*out.X;};
    const double across=side(at);
    const double along=at.Dot(out);
    const bool onRun=along>=Threshold-.01 && along<=4.8 && std::abs(across)<=1.45;
    int preferred=0;
    for (int i=0;i<8;++i)
    {
        const auto delta=Bite(key,i);
        const XY next{at.X+delta.X,at.Y+delta.Y};
        const auto depth=next.Dot(out);
        // Preserve the entrance for crouched retreat. Actual roots,
        // obstructions and the complete leg still require a live sweep.
        const double offset=side(next);
        constexpr double front=Threshold-.001,back=-.82,width=.75;
        if (depth<front && depth>back && std::abs(offset)<width) continue;
        // A grazing hop can pass across the lip with both ends clear.
        // Keep a path out for an animal already on the apron.
        if ((along>=front || along<=back || std::abs(across)>=width) &&
            std::min(along,depth)<front && std::max(along,depth)>back &&
            std::min(across,offset)<width && std::max(across,offset)>-width) continue;
        int slot=moves.Count++;
        if (onRun && depth>=.8 && depth<=4.3 && std::abs(offset)<=1.2)
        {
            while (slot>preferred)
            {
                moves.Hops[slot]=moves.Hops[slot-1];
                --slot;
            }
            ++preferred;
        }
        moves.Hops[slot]=delta;
    }
    return moves;
}

// Fold at the threshold, then realign over the planted anchor before
// translating. Keep the original departure window even for partial turns.
// A deflected exit first lands at its accepted position via SettleWarren.
inline double Pivot(bool low,bool leaving,bool planted,double degrees)
{
    if (!low || !planted) return 0.;
    if (leaving) return .26;
    return .26*std::min(1.,std::abs(degrees)/180.);
}

inline double Facing(double age,double lead)
{
    return lead>0. ? Ramp(-lead,0.,age) : Ramp(0.,.15,age);
}

constexpr double TorsoRadiusCm=20.;

inline double FoldLead(bool low,bool leaving,bool planted,double initial)
{
    return low && !leaving && planted && initial<1. ? .12 : 0.;
}

constexpr double LowCeilingCm=1.56;
inline double LowLift(double age,double duration,double initial)
{
    // Preserve an interrupted pose. Allocate only the remaining clearance
    // to this hop. Two independently full-height arcs would stack.
    const auto t=std::clamp(age/duration,0.,1.);
    const double arc=4.*t*(1.-t);
    const double travel=t*t*(3.-2.*t);
    return initial*(1.-travel)+std::max(0.,LowCeilingCm-initial)*arc;
}

inline double Duck(double age,double duration,double initial,bool low,bool leaving)
{
    if (leaving) return initial*(1.-Ramp(.65*duration,duration,age));
    return Coast::Mix(initial,low?1.:0.,Ramp(0.,.12,age));
}

inline double Rest(std::uint32_t key,std::uint32_t serial)
{
    return 3.5+3.*Unit(key^Scramble(serial));
}

// Only a first distant sighting leaves time to lift the ears before
// bolting. No extra stop between bounds or on a close, rushing approach.
template<class People>
double ListenBeforeFlight(std::uint32_t key,bool first,bool rush,const People& offsets)
{
    if (!first || rush) return 0.;
    double nearest=1.e6;
    for (const auto& p:offsets) nearest=std::min(nearest,p.Size2());
    return nearest<1.e6 ? (.15+.09*Unit(key+721u))*Ramp(9.,20.,nearest) : 0.;
}

enum class Obstruction { Escape, Stop, Wait };
// Never redirect a bound in mid-air to a blocked door. An outside
// grazer can use its ordinary escape choices instead. A rabbit already
// under cover only retries the interrupted path, never hops through wood.
inline Obstruction Blocked(Step current,Step next,bool moving)
{
    if (current==Step::Free) return Obstruction::Escape;
    if (moving) return Obstruction::Stop;
    if (next==Step::Leave || current==Step::Retry) return Obstruction::Wait;
    return Obstruction::Escape;
}

inline bool InPocket(double along) { return along<.03-Pocket; }

template<class People>
bool MayAdvance(Step phase,double along,bool alarm,bool guarded,const People& people,XY remaining)
{
    // While still turning under cover, a person arriving from behind
    // also cancels emergence. After committing, never turn toward them.
    if (phase==Step::Leave && InPocket(along)) return !guarded && !alarm;
    return !guarded || Hare::Away(people,remaining.Unit());
}

// Plan the full outward hop against the same personal space as the
// occupied pocket. People are measured from the last accepted position.
// A stationary witness can be outside 8 m there but inside it at the lip.
inline double ExitGap2(XY offset,XY travel)
{
    const double length2=travel.Size2();
    const double t=length2>0. ? std::clamp(offset.Dot(travel)/length2,0.,1.) : 0.;
    return XY{offset.X-t*travel.X,offset.Y-t*travel.Y}.Size2();
}

// A late arrival may stop a pivot from either side. Once committed,
// allow travel away from them. Never redirect a bound in mid-air.
inline bool ExitSafe(double along,XY offset,XY remaining)
{
    if (ExitGap2(offset,remaining)>=QuietRadius*QuietRadius) return true;
    return !InPocket(along) && offset.Dot(remaining.Unit())<=1.e-7;
}

// A stationary interrupted leg is just settling its lift. Repeated
// obstruction tests there could keep restarting the same retry timer.
// During a real turn the body has not moved yet but the target differs.
template<class Check>
bool Recheck(Step phase,XY remaining,Check&& clear)
{
    return (phase!=Step::Leave && phase!=Step::Enter && phase!=Step::Approach) ||
        remaining.Size2()<1.e-10 || clear();
}

// All planar vectors use the same orthonormal frame. Person offsets
// are relative to the rabbit. Only the ordinary host sensor can initiate
// retreat. A bystander can veto a crossing even when hidden by a root.
template<class People>
Plan Route(Step phase,XY at,XY out,bool alarm,const People& people,double now,double quietUntil)
{
    const double along=at.Dot(out),side=at.X*out.Y-at.Y*out.X;
    const auto move=[&](double goal,Step action)
    {
        const XY delta{goal*out.X-at.X,goal*out.Y-at.Y};
        if (!Hare::Away(people,delta.Unit())) return Plan{};
        return Plan{action,delta.Size2()>1.65*1.65?delta.Unit().Scale(1.65):delta};
    };
    const auto canLeave=[&](XY delta)
    {
        if (alarm || now<quietUntil) return false;
        for (const auto& offset:people)
            if (ExitGap2(offset,delta)<QuietRadius*QuietRadius) return false;
        return true;
    };
    const XY outward{Threshold*out.X-at.X,Threshold*out.Y-at.Y};
    // An emerging animal has been cut off. Return only by a course
    // that also clears the second visitor.
    if (phase==Step::Leave || phase==Step::Retry)
    {
        if (InPocket(along)) return {Step::Wait};
        const auto retreat=move(-Pocket,Step::Enter);
        if (retreat.Action!=Step::Free) return retreat;
        // A distant watcher behind the arch can indefinitely rule out
        // retreat. Only a settled, quiet resident on the signed lane may
        // try the unobstructed outward alternative. Both sweeps still run.
        if (phase==Step::Retry && along<Threshold && std::abs(side)<=.001 && canLeave(outward))
            return {Step::Leave,outward};
        return {Step::Retry};
    }
    if (phase==Step::Enter || phase==Step::Wait)
    {
        if (!canLeave(outward)) return {Step::Wait};
        return {Step::Leave,outward};
    }
    if (!alarm && phase!=Step::Approach) return {};
    if (along<.25 || along>4.8 || std::abs(side)>1.45) return {};
    // V6's free prism is certified along the fitted centreline. A
    // diagonal from a close offset may clear the collision capsules but
    // still clip visible wood. Allow only numeric tolerance. Farther
    // offsets must reach the validated threshold before turning inward.
    if (along<=Threshold+.08 && std::abs(side)<=.001)
        return move(-Pocket,Step::Enter);
    if (along<=Threshold+.01) return {};
    return move(Threshold,Step::Approach);
}
}
