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
inline double Duck(double age,double duration,double initial,bool low,bool leaving)
{
    if (leaving) return initial*(1.-Ramp(.65*duration,duration,age));
    return Coast::Mix(initial,low?1.:0.,Ramp(0.,.12,age));
}

inline double Rest(std::uint32_t key,std::uint32_t serial)
{
    return 3.5+3.*Unit(key^Scramble(serial));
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
    // An emerging animal has been cut off. Return only by a course
    // that also clears the second visitor.
    if (phase==Step::Leave || phase==Step::Retry)
    {
        if (along<-.49) return {Step::Wait};
        const auto retreat=move(-Pocket,Step::Enter);
        if (retreat.Action==Step::Free) return {Step::Retry};
        return retreat;
    }
    if (phase==Step::Enter || phase==Step::Wait)
    {
        if (alarm || now<quietUntil) return {Step::Wait};
        for (const auto& offset:people)
            if (offset.Size2()<QuietRadius*QuietRadius) return {Step::Wait};
        return {Step::Leave,{Threshold*out.X-at.X,Threshold*out.Y-at.Y}};
    }
    if (!alarm && phase!=Step::Approach) return {};
    if (along<.25 || along>4.8 || std::abs(side)>1.45) return {};
    if (along<=Threshold+.08 && std::abs(side)<=.07)
        return move(-Pocket,Step::Enter);
    if (along<=Threshold+.01) return {};
    return move(Threshold,Step::Approach);
}
}
