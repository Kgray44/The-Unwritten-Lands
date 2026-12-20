#pragma once
#include "BankSpan.h"

namespace Terra::Woodland::Banks
{
// Proposed V6 span geometry. Horizontal dimensions in metres. A different
// body must use its own contact contract. The grade and upper-stage bounds
// remain mandatory even if the physical route owner later rejects the span.
namespace Crossing
{
inline constexpr double Width=.48,Tread=.32,Thickness=.32,Pad=.35,Landing=1.20,Lane=1.;
inline Request Axis(double x,double y,double dx,double dy,double length)
{
    return {x,y,dx,dy,length,Width,Pad,Landing,Lane,.50,.01,.16,.30,.40};
}

struct LandingStep
{
    double Min,Max;
    bool operator==(const LandingStep&) const=default;
};
struct Seat
{
    Profile Bed;
    double Air,Shallow,Deep; // worst signed freeboard and both pad extrema
    double PadGrade;
    LandingStep Negative,Positive;
    bool operator==(const Seat&) const=default;
};

// Read the same post-carve faces and check the full player-width corridor,
// including both approaches. This is only a terrain + projected mask screen.
// Full-body headroom and crossing rights cannot be decided from a terrain map.
template<class Read,class Clear>
inline std::optional<Seat> Survey(const Valley::World& w,Stamp key,const Request& r,
                                 const Read& read,const Clear& clear)
{
    if (r!=Axis(r.X,r.Y,r.DX,r.DY,r.Length)) return {};
    auto p=Measure(w,key,r,read,clear);
    if (!p || !p->FullRun()) return {};
    double air=1.e6,lo=1.e6,hi=0.;
    for (const auto& bin:p->Stations)
    {
        const double s=.5*(bin.Begin+bin.End);
        const auto open=clear(key,r.X+s*r.DX,r.Y+s*r.DY,.5*std::hypot(bin.End-bin.Begin,Lane));
        if (!open || !*open) return {};
        if (bin.WaterGap) air=std::min(air,*bin.WaterGap);
        if (s<p->Negative.End || s>p->Positive.Begin)
        {
            if (bin.WaterGap) return {};
            lo=std::min(lo,-bin.MaxGap);
            hi=std::max(hi,-bin.MinGap);
        }
    }
    if (!(hi>=lo && lo>=r.MinEmbed-1.e-9 && hi<=r.MaxEmbed+1.e-9 &&
          air>=r.Clearance-1.e-9 && air<1.e6)) return {};
    // Reject even a narrow steep cut immediately under a landing.
    double grade=0.;
    for (const auto& bank:{p->Negative,p->Positive})
        if (!Detail::Band(key,r,bank.Begin,bank.End,r.Width,read,
            [](double,double,bool wet){return !wet;},grade) || grade>r.MaxApproachGrade) return {};
    // Exact closed end faces of the worn top against dry ground. The
    // clipped line includes every edge break on both ground witnesses.
    LandingStep negative{},positive{};
    for (int d:{-1,1})
    {
        auto& step=d<0 ? negative : positive;
        step.Min=1.e6;
        const double s=d*.5*r.Length;
        const auto visit=[&](double,double z,bool wet)
        {
            const double delta=p->Z+s*p->Grade+Thickness-z;
            step.Min=std::min(step.Min,delta);
            step.Max=std::max(step.Max,delta);
            return !wet;
        };
        if (!Detail::Band(key,r,s,s,Tread,read,visit,grade) ||
            !(step.Min>=Thickness-r.MaxEmbed-1.e-8 && step.Max<=Thickness-r.MinEmbed+1.e-8 &&
              step.Min<=step.Max && grade<=r.MaxApproachGrade)) return {};
    }
    return Seat{std::move(*p),air,lo,hi,grade,negative,positive};
}

// A successful survey cannot authorize a crossing. Check the same immutable
// seat on the current bed and masks, then require all external clearances.
// Callers must discard a result if the acquisition epoch subsequently changes.
struct Clearance
{
    Stamp Input;
    bool Player=false,Spectator=false,Boat=false,Ford=false,Flow=false,Rights=false;
};
template<class Read,class Clear,class Check>
inline bool Recheck(const Valley::World& w,Stamp current,const Seat& candidate,
                    const Read& read,const Clear& clear,const Check& check)
{
    if (candidate.Bed.Input!=current) return false;
    const auto verified=Survey(w,current,candidate.Bed.Axis,read,clear);
    if (!verified || *verified!=candidate) return false;
    const std::optional<Clearance> a=check(*verified);
    return a && a->Input==current && a->Player && a->Spectator && a->Boat &&
        a->Ford && a->Flow && a->Rights;
}
}
}
