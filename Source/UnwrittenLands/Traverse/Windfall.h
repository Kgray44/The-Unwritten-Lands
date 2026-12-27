#pragma once

#include "TravellingGesture.h"
#include <algorithm>
#include <cstdint>

namespace Traverse
{
// Centimetres relative to the capsule centre at approach. The caller supplies
// a fixed forward axis for the entire transaction. No camera transform.
struct Offset { double Forward=0., Up=0.; };
struct Witness
{
    std::uint64_t World=0, Obstacle=0, Landing=0;
    bool operator==(const Witness&) const = default;
};
struct Approach
{
    Witness Seen;
    double Radius=0., HalfHeight=0., Step=0., WalkableZ=0.;
    double ForwardSpeed=0., Speed=0., WalkLimit=0.;
    double Face=0., Thickness=0., Rise=0., ExitHeight=0., ExitNormalZ=0.;
    Hand Busy=Hand::Both;
    bool Grounded=false, Permitted=false, Stable=false, Supported=false;
    bool ExitOccupied=false;
};
enum class Result
{
    Walk, Step, NeedPress, Stale, Denied, Load, Pace, Shape, Bank, Blocked,
    Ready, Crossing, Returning, Landed, Returned, Fall, Released
};

struct Route
{
    Approach Start;
    double Seconds=0.;
    // Leave enough level runout for a second footprint beyond the obstacle.
    static double Distance(const Approach& A) { return A.Face+A.Thickness+A.Radius+40.; }
    static constexpr int Segments=32;

    Offset At(int I) const
    {
        const auto& A=Start;
        const double T=double(I)/Segments;
        const double Crest=A.Rise+8.;
        // Reach full clearance before the leading edge of the capsule.
        // Ease the vertical component, including the return to ground.
        const auto Ease=[](double T){return T*T*(3.-2.*T);};
        const double In=A.Face-A.Radius-4.;
        const double Out=A.Face+A.Thickness+A.Radius+4.;
        constexpr double Ramp=10./Segments;
        // Match horizontal speed on both sides of each crest boundary.
        // Monotone Hermite ramps keep the capsule inside the swept corridor.
        constexpr double Span=1.-2.*Ramp;
        const double InRate=In/Ramp, OutRate=(Distance(A)-Out)/Ramp;
        const double MidRate=(Out-In)/Span;
        const double Enter=std::min(InRate,MidRate), Leave=std::min(OutRate,MidRate);
        const auto Travel=[&](double U,double Width,double StartX,double EndX,double V0,double V1)
        {
            return StartX+(EndX-StartX)*Ease(U)+Width*U*(1.-U)*((1.-U)*V0-U*V1);
        };
        if (T<Ramp)
        {
            const double U=T/Ramp;
            return {Travel(U,Ramp,0.,In,InRate,Enter),Crest*Ease(U)};
        }
        if (T>1.-Ramp)
        {
            const double U=(T-1.+Ramp)/Ramp;
            return {Travel(U,Ramp,Out,Distance(A),Leave,OutRate),Crest+(A.ExitHeight-Crest)*Ease(U)};
        }
        return {Travel((T-Ramp)/Span,Span,In,Out,Enter,Leave),Crest};
    }
    Offset Sample(double Progress) const
    {
        const double P=Progress*Segments;
        const int I=std::min(int(P),Segments-1);
        const auto A=At(I), B=At(I+1);
        return {A.Forward+(B.Forward-A.Forward)*(P-I), A.Up+(B.Up-A.Up)*(P-I)};
    }
};

inline Result Select(const Approach& A, Action Intent)
{
    if (!A.Grounded || !A.Permitted) return Result::Denied;
    // No carried envelope is admitted for a vault yet. Leave custody alone.
    if (Intent==Action::Vault && A.Busy!=Hand::None) return Result::Load;
    if (A.ExitOccupied) return Result::Blocked;
    if (!A.Stable) return Result::Denied;
    if (!(A.Radius>0. && A.Radius<=A.HalfHeight && A.HalfHeight<=250. &&
        A.Step>=0. && A.Step<A.HalfHeight && A.Rise>0. && A.WalkableZ>0. && A.WalkableZ<=1.))
        return Result::Shape;
    // This result only delegates to ordinary step-up, including pack clearance.
    if (A.Rise<=A.Step) return Result::Step;
    if (Intent!=Action::Vault) return Result::NeedPress;
    if (!A.Seen.World || !A.Seen.Obstacle || !A.Seen.Landing) return Result::Stale;
    if (!(A.ForwardSpeed>=120. && A.ForwardSpeed>=.85*A.Speed && A.ForwardSpeed<=A.Speed+1. &&
        A.Speed<=600. && WalkPace(A.Speed,A.WalkLimit))) return Result::Pace;
    if (!(A.Face>=A.Radius+30. && A.Face<=A.Radius+85. && A.Thickness>=5. && A.Thickness<=85. &&
        A.Rise<=std::min(A.HalfHeight,95.))) return Result::Shape;
    if (!(A.Supported && A.ExitNormalZ>=A.WalkableZ && A.ExitNormalZ<=1. &&
        A.ExitHeight<=A.Step && A.ExitHeight>=-A.Step)) return Result::Bank;
    return Result::Ready;
}

template<class Body>
Result Preview(const Approach& A, Action Intent, Body& Driver, Route& Out)
{
    const Result Choice=Select(A,Intent);
    if (Choice!=Result::Ready) return Choice;
    Route Proposed{A,std::clamp(Route::Distance(A)/A.ForwardSpeed,.62,1.05)};
    for (int I=0; I<Route::Segments; ++I)
        if (!Driver.Clear(Proposed.At(I),Proposed.At(I+1))) return Result::Blocked;
    Out=Proposed;
    return Result::Ready;
}

// Owned by one Core movement session. Submit only the press serial and the
// observed witness. Both geometry reads and every move are authority-side.
struct Crossing
{
    Route Path{};
    std::uint64_t LastPress=0;
    double Progress=0.;
    Result State=Result::Walk;
    bool Active() const { return State==Result::Crossing || State==Result::Returning; }

    template<class Body>
    Result Commit(std::uint64_t Serial, Action Intent, Witness Seen, Body& Driver)
    {
        if (Intent!=Action::Vault) return Result::NeedPress;
        if (!Serial || Serial<=LastPress) return Result::Stale;
        LastPress=Serial; // rejection consumes the edge too
        if (Active()) return Result::Denied;
        const Approach Fresh=Driver.Measure();
        if (Fresh.Seen!=Seen) return Result::Stale;
        const auto Decision=Preview(Fresh,Intent,Driver,Path);
        if (Decision!=Result::Ready) return Decision;
        if (!Driver.Valid(Path) || !Driver.At({})) return Result::Stale;
        if (!Driver.Begin()) return Result::Denied;
        Progress=0.;
        return State=Result::Crossing;
    }

    // Interruptions unwind through the actual swept path, never by restoring
    // an old transform. If the escape closes too, Core retains physical falling.
    template<class Body>
    Result Advance(double Dt, bool Cancel, Body& Driver)
    {
        if (!Active()) return State;
        if (!Driver.At(Path.Sample(Progress)))
        {
            Driver.Release();
            return State=Result::Released; // host correction or movement owner changed
        }
        if (State==Result::Crossing && (Cancel || !std::isfinite(Dt) || Dt<0. || Dt>.25 || !Driver.Valid(Path)))
            State=Result::Returning;
        if (!(Dt>0.) || !std::isfinite(Dt)) return State;
        const bool Back=State==Result::Returning;
        const double End=std::clamp(Progress+(Back ? -1. : 1.)*std::min(Dt,.25)/Path.Seconds,0.,1.);
        // Never cut a corner during a long frame. Retrace identical segments.
        while (Progress!=End)
        {
            const double I=Progress*Route::Segments;
            const double Next=Back ? std::max(End,(std::ceil(I)-1.)/Route::Segments)
                                   : std::min(End,(std::floor(I)+1.)/Route::Segments);
            const auto From=Path.Sample(Progress), To=Path.Sample(Next);
            if (!Driver.Clear(From,To))
            {
                if (!Back) return State=Result::Returning;
                Driver.Release();
                return State=Result::Fall;
            }
            if (!Driver.Move(From,To))
            {
                Driver.Release(); // may have advanced partially, no stale rewind
                return State=Result::Fall;
            }
            Progress=Next;
        }
        if (Progress!=(Back ? 0. : 1.)) return State;
        if (!Driver.Finish(Back))
        {
            Driver.Release();
            return State=Result::Fall;
        }
        return State=Back ? Result::Returned : Result::Landed;
    }
};
}
