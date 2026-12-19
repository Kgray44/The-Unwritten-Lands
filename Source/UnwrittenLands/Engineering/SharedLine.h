#pragma once
#include "Strand.h"

// One host-owned, direct line per shot. No actor, input, renderer or workshop.
// WorldHi and WorldLo are the two halves of the world identifier. LocalCm
// is a fixed point on a host-resolved component. WorldCm is its current pose.
// The host validates supports, permission and the entire swept path before
// supplying BOTH ends from one step. Loss of any of these calls Destroy.
namespace Ingenuity::LineV1
{
using Flex::Point;
using Id=std::uint64_t;
struct Key
{
    Id WorldHi=0,WorldLo=0,WorldRevision=0,Line=0,Generation=0;
    bool operator==(const Key&) const=default;
};
struct Stamp
{
    Key Identity{};
    Id Step=0,Route=0;
    bool operator==(const Stamp&) const=default;
};
struct End
{
    Id Body=0,Component=0,Generation=0;
    Point LocalCm{},WorldCm{};
    bool operator==(const End&) const=default;
};
struct Sample
{
    Stamp Tag{};
    End A{},B{};
    double PaidM=0.;
    bool operator==(const Sample&) const=default;
};
enum class Phase { Empty,Flight,Latched,Recalling,Released };
struct State
{
    Sample Current{};
    Phase Mode=Phase::Empty;
    double RoutedM=0.,SlackM=0.,CapacityM=0.;
    bool operator==(const State&) const=default;
    bool Live() const {return Mode==Phase::Flight || Mode==Phase::Latched || Mode==Phase::Recalling;}
};
struct Result
{
    bool Ok=false;
    const char* Why="Unavailable";
};

namespace Detail
{
inline bool Valid(const Key& K)
{
    return (K.WorldHi || K.WorldLo) && K.WorldRevision && K.Line && K.Generation;
}
inline bool WorldPoint(Point P)
{
    // Retain double precision world coordinates. Only local differences
    // go into Strand. Bound before subtracting or squaring, even on /fp:fast.
    return Flex::ContactDetail::FiniteCm(P*.000001);
}
inline bool Valid(const End& E)
{
    return E.Body && E.Component && E.Generation &&
        Flex::ContactDetail::FiniteCm(E.LocalCm) && WorldPoint(E.WorldCm);
}
inline bool SameMount(const End& A,const End& B)
{
    return A.Body==B.Body && A.Component==B.Component && A.Generation==B.Generation && A.LocalCm==B.LocalCm;
}
inline Result Check(const Sample& S,double Capacity)
{
    if (!Valid(S.Tag.Identity) || !S.Tag.Step || !S.Tag.Route) return {false,"Missing line stamp"};
    if (!Valid(S.A) || !Valid(S.B)) return {false,"Unresolved endpoint"};
    if (!Flex::ContactDetail::FiniteCm(Capacity) || Capacity<=0. || Capacity>10000. ||
        !Flex::ContactDetail::FiniteCm(S.PaidM) || S.PaidM<0. || S.PaidM>Capacity)
        return {false,"Outside drum capacity"};
    if ((S.B.WorldCm-S.A.WorldCm).Size()*.01>S.PaidM+1.e-8) return {false,"Insufficient line"};
    return {true,"Ready"};
}
}

class Drive;
class Line
{
    friend class Drive;
    State Value{};
    bool Retired=false,Coupled=false;
    Id BeforeLatch=0;
    void Set(const Sample& S,Phase Mode)
    {
        Value.Current=S;
        Value.Mode=Mode;
        Value.RoutedM=(S.B.WorldCm-S.A.WorldCm).Size()*.01;
        Value.SlackM=std::max(0.,S.PaidM-Value.RoutedM);
    }
    Result Move(const Sample& S,Phase Next)
    {
        const auto& Old=Value.Current;
        if (Coupled && Next==Phase::Latched) return {false,"Use the attached drive"};
        if (S.Tag.Identity!=Old.Tag.Identity || S.Tag.Step<=Old.Tag.Step)
            return {false,"Stale line or step"};
        const auto Check=Detail::Check(S,Value.CapacityM);
        if (!Check.Ok) return Check;
        if (!Detail::SameMount(Old.A,S.A)) return {false,"Muzzle changed"};
        const bool Changed=!Detail::SameMount(Old.B,S.B);
        const bool Swap=Next!=Value.Mode && (Next==Phase::Latched || Next==Phase::Recalling);
        if ((Changed && !Swap) || S.Tag.Route!=Old.Tag.Route+Id(Changed))
            return {false,"Endpoint or route changed"};
        if (Next==Phase::Recalling && S.PaidM>Old.PaidM)
            return {false,"Recall cannot feed"};
        if (Next!=Phase::Recalling && S.PaidM<Old.PaidM)
            return {false,"Take-up requires recall or drive"};
        if (Value.Mode==Phase::Latched && Next==Phase::Latched && S.PaidM!=Old.PaidM)
            return {false,"Latched payout requires drive"};
        BeforeLatch=Next==Phase::Latched && Value.Mode==Phase::Flight ? Old.Tag.Route : 0;
        Set(S,Next);
        return {true,"Updated"};
    }
public:
    Line()=default;
    Line(const Line&)=delete;
    Line& operator=(const Line&)=delete;
    const State& Read() const {return Value;}
    Result Create(const Sample& S,double CapacityM)
    {
        if (Retired || Value.Mode!=Phase::Empty) return {false,"Use a fresh shot"};
        const auto Check=Detail::Check(S,CapacityM);
        if (!Check.Ok) return Check;
        Value.CapacityM=CapacityM;
        Set(S,Phase::Flight);
        return {true,"Created"};
    }
    Result Feed(const Sample& S)
    {
        return Value.Mode==Phase::Flight ? Move(S,Phase::Flight) : Result{false,"Not in flight"};
    }
    Result Latch(const Sample& S)
    {
        return Value.Mode==Phase::Flight ? Move(S,Phase::Latched) : Result{false,"Not in flight"};
    }
    Result Idle(const Sample& S)
    {
        if (!Value.Live() || Value.Current.PaidM!=S.PaidM) return {false,"Idle requires unchanged payout"};
        return Move(S,Value.Mode);
    }
    Result Recall(const Sample& S)
    {
        if (Value.Mode==Phase::Empty) return {false,"No line"};
        return Move(S,Phase::Recalling);
    }
    // Same-step manual release wins over any pending traction. The saved
    // endpoints are last known values for recall, never a live attachment.
    Result Release(Stamp Tag)
    {
        const auto& Old=Value.Current.Tag;
        const bool Simultaneous=BeforeLatch && Value.Mode==Phase::Latched && Tag.Step==Old.Step &&
            Tag.Route==BeforeLatch && Old.Route==BeforeLatch+1;
        if (!Value.Live() || Tag.Identity!=Old.Identity || (Tag.Route!=Old.Route && !Simultaneous) || Tag.Step<Old.Step)
            return {false,"Stale release"};
        Value.Current.Tag.Step=Tag.Step;
        Value.Mode=Phase::Released;
        return {true,"Released"};
    }
    Result Destroy(Key Identity)
    {
        if (Value.Mode==Phase::Empty || Value.Current.Tag.Identity!=Identity)
            return {false,"No matching line"};
        Value={};
        Retired=true;
        return {true,"Destroyed"};
    }
};

// Presentation consumes a snapshot, never writes a Line. Origin is a
// fixed translation near the shot. Use the renderer's existing Body once.
template<int Links>
Result Shape(Flex::Span<Links>& Body,const State& View,Point OriginCm,double Seconds,
    bool& Changed,Point AccelerationCmS2={0.,0.,-980.665})
{
    using Flex::ContactDetail::FiniteCm;
    Changed=false;
    const auto& S=View.Current;
    if (!View.Live() || !Detail::Check(S,View.CapacityM).Ok || !Detail::WorldPoint(OriginCm) ||
        !FiniteCm(Seconds) || Seconds<0. || !FiniteCm(AccelerationCmS2))
        return {false,"No valid presentation sample"};
    const Point A=S.A.WorldCm-OriginCm,B=S.B.WorldCm-OriginCm;
    if (!FiniteCm(A) || !FiniteCm(B)) return {false,"Move the presentation origin closer"};
    Changed=Body.Advance(Seconds,A,B,S.PaidM*100.,AccelerationCmS2);
    if (Body.Nodes.front()!=A || Body.Nodes.back()!=B) return {false,"Invalid strand settings"};
    return {true,Changed ? "Changed" : Body.Sleeping ? "Resting" : "Unchanged"};
}
}
