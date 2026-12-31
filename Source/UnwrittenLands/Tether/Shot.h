#pragma once

#include "Action.h"
#include "../Engineering/SharedLine.h"
#include <optional>

namespace Tether
{
namespace Line = Ingenuity::LineV1;
using Line::End;
using Line::Point;
using Line::Id;

struct FImpact
{
    Point Centre{}, Contact{}, Normal{};
    bool Penetrating = false;
};

// The host obtains the actual first hit and retains its component reference.
// Only this device owns the hook, never the player or the target.
class FShot : public FAction
{
public:
    static constexpr double RadiusCm = 3.;
    static constexpr double SpeedCmS = 3600.;
    static constexpr double ReturnCmS = 4800.;
    static constexpr double Step = 1./120.;

    // The sight readout and launch share exactly the same low arc. Caller
    // supplies the checked, nonzero muzzle-to-target offset and cm units.
    static Point LowArc(Point Offset,Point GravityCmS2,double ReachCm)
    {
        // Solve the real low ballistic trajectory for an in-range point.
        // If u=t², |Offset - G*u/2|² = Speed²*u. Use the stable
        // smaller root to avoid subtracting nearly equal large terms.
        const double Distance2=Offset.Dot(Offset);
        const double Gravity2=GravityCmS2.Dot(GravityCmS2);
        const double Q=SpeedCmS*SpeedCmS+Offset.Dot(GravityCmS2);
        const double Discriminant=Q*Q-Gravity2*Distance2;
        if (Distance2>0. && Offset.Size()<=ReachCm && Q>0. && Discriminant>=0. &&
            std::isfinite(Discriminant))
        {
            const double Time2=2.*Distance2/(Q+std::sqrt(Discriminant));
            if (Time2>0. && std::isfinite(Time2))
                return Offset-GravityCmS2*(.5*Time2);
        }
        // Preserve the original unpromised direction for no feasible
        // in-range solution. Live range, obstruction, and catch checks
        // remain mandatory, including for a mathematically feasible aim.
        Point Aim = Offset;
        for (int I=0; I<3; ++I)
        {
            const double T = std::min(ReachCm, Aim.Size()) / SpeedCmS;
            Aim = Offset - GravityCmS2*(.5*T*T);
        }
        return Aim;
    }

    void SetFocus(bool Value)
    {
        FAction::SetFocus(Value);
        if (!Focus && Closing) Release();
    }

    bool ConfirmGrip(const Line::Stamp& Expected)
    {
        if (!Closing || !Focus || Mode!=EStage::Seated || Driven || Borrowed ||
            Read().Mode!=Line::Phase::Latched || Read().Current.Tag!=Expected) return false;
        Closing=false;
        Notify(ECue::Caught);
        return true;
    }

    Point Head{}, Facing{1.,0.,0.};
    double Age = 0.;
    const Line::State& Read() const
    {
        static constexpr Line::State Empty{};
        return Cord ? Cord->Read() : Empty;
    }

    bool Claimed() const { return Driven && Read().Mode==Line::Phase::Latched; }
    bool InUse() const { return Borrowed; }

    // Preempt even an edge already queued for the next view. A moving
    // hook must not latch once the hands have been requested elsewhere.
    // A seated player retains the brake and the explicit release path.
    bool Handoff(EHandUse Use)
    {
        if (Use==EHandUse::Grapple) return false;
        SetFocus(false);
        if (Mode==EStage::Flight) Release();
        return Mode==EStage::Ready && !Borrowed && OtherHandUse(Use);
    }

    void ApplyInput(EHandUse Use,bool Focused)
    {
        if (Use==EHandUse::Grapple) SetFocus(Focused);
        else Handoff(Use);
    }

    template<class Operation>
    bool ClaimLine(Line::Stamp Expected, Operation&& Begin)
    {
        return Focus && Visit(Expected,true,Begin);
    }

    template<class Operation>
    bool WithLine(Line::Stamp Expected, Operation&& Use)
    {
        return Visit(Expected,false,Use);
    }

    void Release(ECue Why = ECue::Released)
    {
        Pending = false;
        if (!Loaded()) return;
        Closing = false;
        Driven = false;
        // Transfer may have already released this exact line. Preserve its
        // last accepted sample for recall instead of releasing it twice.
        if (Read().Mode!=Line::Phase::Released && !Cord->Release(Read().Current.Tag).Ok)
        {
            if (!Borrowed) Finish(ECue::Lost);
            return;
        }
        Mode = EStage::Recall;
        Age = 0.;
        Notify(Why);
    }

    void Reset()
    {
        if (Borrowed) { Release(ECue::Lost); return; }
        if (Cord) Finish(ECue::Lost);
        Pending = Held = Up = false;
    }

    // Start only on the input edge. The caller generates a fresh host key,
    // never a client-selected target. Gravity is the current world's cm/s².
    template<class World>
    void Launch(World& W, Line::Key Key, End Mount, Point Eye, Point Forward, double Gravity, double UsableM)
    {
        if (!Pending) return;
        Pending = false;
        Head = Mount.WorldCm;
        if (Mode != EStage::Ready || !Focus || !Up || !Line::Detail::Valid(Key) ||
            !Line::Detail::Valid(Mount) || !Line::Detail::WorldPoint(Eye) ||
            !Unit(Forward) || !Finite(Gravity) || Gravity > 0. || Gravity < -4000. ||
            !Finite(UsableM) || UsableM<=0. || UsableM>10000. ||
            W.Covered(Head, RadiusCm))
        {
            Notify(ECue::Blocked);
            return;
        }

        // Compensate for muzzle parallax and a low ballistic arc to the
        // sighted surface. Every metre of the resulting flight is swept.
        const double Reach = UsableM*100.;
        const Point Target = W.Sight(Eye, Eye + Forward*(Reach + (Eye-Head).Size()));
        const Point Offset = Target-Head;
        if (!Line::Detail::WorldPoint(Target) || Offset.Size() < 20. ||
            Offset.Dot(Forward) < .35*Offset.Size())
        {
            Notify(ECue::Blocked);
            return;
        }
        Acceleration = {0.,0.,Gravity};
        const Point Aim = LowArc(Offset,Acceleration,Reach);
        Facing = Aim*(1./Aim.Size());
        Velocity = Facing*SpeedCmS;
        Age = 0.;
        Line::Sample Start{{Key,1,1},Mount,Hook(Key),0.};
        if (!Cord.emplace().Create(Start,UsableM).Ok) { Finish(ECue::Lost); return; }
        Mode = EStage::Flight;
        Notify(ECue::Fired);
    }

    template<class World>
    void Advance(World& W, Point Muzzle, double Seconds, bool WaitForGrip=false)
    {
        // Movement alone owns the line clock from successful Begin until
        // release. This includes ticks between two movement substeps.
        if (Driven || Borrowed) return;
        if (!Cord) { Head = Muzzle; return; }
        if (!Line::Detail::WorldPoint(Muzzle) || !Finite(Seconds) || Seconds < 0.)
        {
            Finish(ECue::Lost);
            return;
        }
        if (!Focus && (Mode == EStage::Flight || Closing)) Release();
        if (Mode == EStage::Recall)
        {
            Retrieve(W,Muzzle,Seconds);
            return;
        }
        if (Mode == EStage::Seated)
        {
            auto S = Next(Muzzle);
            End Check{};
            if (!W.Resolve(Check) || !Line::Detail::SameMount(S.B,Check) ||
                !Line::Detail::Valid(Check) || (Check.WorldCm-Head).Size() > .1 ||
                !W.ClearPath(Muzzle,Head,true) || !Cord->Idle(S).Ok)
                Finish(ECue::Lost);
            return;
        }

        // Do not skip unchecked motion through a hitch. Limit work to 12
        // sweeps and one direct path check at the accepted frame endpoint.
        const double ReachCm = Read().CapacityM*100.;
        if (Seconds > 12.*Step || Age+Seconds > ReachCm/SpeedCmS+.2)
        {
            Release(ECue::Missed);
            return;
        }
        const int Count = std::clamp(int(std::ceil(Seconds/Step)),1,12);
        const double Dt = Seconds / Count;
        for (int I=0; I<Count; ++I)
        {
            const Point To = Head + Velocity*Dt + Acceleration*(.5*Dt*Dt);
            FImpact Hit;
            if (W.Sweep(Head,To,RadiusCm,Hit))
            {
                Impact(W,Muzzle,Hit,To,WaitForGrip);
                return;
            }
            if ((To-Muzzle).Size() >= ReachCm)
            {
                Release(ECue::Missed);
                return;
            }
            Head = To;
            Velocity = Velocity + Acceleration*Dt;
            Facing = Velocity*(1./Velocity.Size());
            Age += Dt;
        }
        auto S = Next(Muzzle);
        S.B.WorldCm = Head;
        S.PaidM = std::max(S.PaidM,(Head-Muzzle).Size()*.01);
        if (!W.ClearPath(Muzzle,Head,false) || !Cord->Feed(S).Ok) Finish(ECue::Lost);
    }

    // The brake has released. Change the endpoint to the free head and
    // keep its orientation fixed until the four shoes have cleared the wood.
    template<class World>
    void OpenGrip(World& W,Point Muzzle)
    {
        if (Mode!=EStage::Recall || Borrowed || Driven || !Cord) return;
        auto S=Next(Muzzle);
        SwapHead(S,Hook(S.Tag.Identity));
        if (!Line::Detail::WorldPoint(Muzzle) || !W.ClearPath(Muzzle,Head,false) ||
            !Cord->Recall(S).Ok) Finish(ECue::Returned);
    }

private:
    std::optional<Line::Line> Cord;
    Point Acceleration{}, Velocity{};
    bool Driven = false, Borrowed = false, Closing = false;

    template<class Operation>
    bool Visit(Line::Stamp Expected, bool Starting, Operation& Use)
    {
        if (Closing || Borrowed || Driven==Starting || Mode!=EStage::Seated ||
            Read().Mode!=Line::Phase::Latched || Expected!=Read().Current.Tag) return false;
        const auto Before = Read().Current;
        Borrowed = true;
        const bool Keep = Use(*Cord);
        Borrowed = false;

        // No callback may replace the seated head or reuse a different shot.
        const auto& Now = Read().Current;
        if ((Read().Mode!=Line::Phase::Latched && Read().Mode!=Line::Phase::Released) ||
            Now.Tag.Identity!=Before.Tag.Identity || Now.Tag.Route!=Before.Tag.Route ||
            !Line::Detail::SameMount(Now.A,Before.A) || Now.B!=Before.B)
        {
            Finish(ECue::Lost);
            return false;
        }
        if (Read().Mode==Line::Phase::Released)
        {
            Release();
            return false;
        }
        // A refused Begin leaves the light catch alone. Failed movement
        // after a successful Begin can never fall back to unpowered Idle.
        if (Starting && Keep && !Focus) Release();
        else if (Starting && Now==Before) Driven = Keep;
        else if (Starting || !Keep) Release(ECue::Lost);
        return Driven;
    }

    static bool Finite(double V) { return Ingenuity::Flex::ContactDetail::FiniteCm(V); }
    static bool Unit(Point V) { return Finite(V.Dot(V)) && std::abs(V.Dot(V)-1.) < .001; }
    End Hook(const Line::Key& Key) const { return {Key.Line,Key.Line,Key.Generation,{},Head}; }

    void Finish(ECue Why)
    {
        Closing = false;
        Driven = false;
        Cord->Destroy(Read().Current.Tag.Identity);
        Cord.reset();
        Mode = EStage::Ready;
        Age = 0.;
        Notify(Why);
    }
    Line::Sample Next(Point Muzzle) const
    {
        auto S = Read().Current;
        ++S.Tag.Step;
        S.A.WorldCm = Muzzle;
        return S;
    }
    static void SwapHead(Line::Sample& S, const End& Tip)
    {
        if (!Line::Detail::SameMount(S.B,Tip)) ++S.Tag.Route;
        S.B = Tip;
    }

    template<class World>
    void Impact(World& W, Point Muzzle, const FImpact& Hit, Point To,bool WaitForGrip)
    {
        const Point Segment = To-Head;
        const double Along = std::clamp((Hit.Centre-Head).Dot(Segment) /
            std::max(1.e-12,Segment.Dot(Segment)),0.,1.);
        if (Hit.Penetrating || !Line::Detail::WorldPoint(Hit.Centre) ||
            !Line::Detail::WorldPoint(Hit.Contact) ||
            (Hit.Centre-(Head+Segment*Along)).Size() > .1 ||
            (Hit.Contact-Hit.Centre).Size() > RadiusCm+1. ||
            (Hit.Contact-Muzzle).Size() > Read().CapacityM*100.)
        {
            Release(ECue::Blocked);
            return;
        }
        auto S = Next(Muzzle);
        const double Reach = (Hit.Contact-Muzzle).Size()*.01;
        End Support{};
        if (Reach >= .35 && Unit(Hit.Normal) && Facing.Dot(Hit.Normal) <= -.10 &&
            W.Resolve(Support) && Line::Detail::Valid(Support) &&
            (Support.WorldCm-Hit.Contact).Size() <= 1. &&
            W.ClearPath(Muzzle,Support.WorldCm,true))
        {
            SwapHead(S,Support);
            // Leave a short free tail for settling and changing grip. No
            // take-up or force while latched in T01. Moving beyond it ends
            // the shot rather than moving a body without a traction owner.
            S.PaidM = std::min(Read().CapacityM,std::max(S.PaidM,Reach+.75));
            if (!Cord->Latch(S).Ok) { Finish(ECue::Lost); return; }
            Head = Support.WorldCm;
            Facing = Hit.Normal*(-1.);
            Mode = EStage::Seated;
            Age = 0.;
            // The host may have selected the fixed head instead of the
            // folding clamp at impact. Only a real clamp waits for a lock.
            if constexpr (requires { W.GripSelected(); }) WaitForGrip=W.GripSelected();
            Closing=WaitForGrip;
            if (!Closing) Notify(ECue::Caught);
            return;
        }

        Head = Hit.Centre;
        S.B.WorldCm = Head;
        S.PaidM = std::max(S.PaidM,(Head-Muzzle).Size()*.01);
        if (!Cord->Feed(S).Ok) { Finish(ECue::Lost); return; }
        Release(Reach < .35 ? ECue::Blocked : ECue::Glanced);
    }

    template<class World>
    void Retrieve(World& W, Point Muzzle, double Seconds)
    {
        Age += Seconds;
        const Point Delta = Muzzle-Head;
        const double Distance = Delta.Size();
        const double Run = Seconds*ReturnCmS;
        if (Distance <= Run+.5 || Age >= Read().CapacityM*100./ReturnCmS+.15)
        {
            Head = Muzzle;
            Finish(ECue::Returned);
            return;
        }
        // Recall is cosmetic. An occluded return retires in place, never
        // passes through a new blocker and cannot seat a second time.
        if (!W.ClearPath(Muzzle,Head,false)) { Finish(ECue::Returned); return; }
        Facing = Delta*(-1./Distance);
        Head = Head + Delta*(Run/Distance);
        auto S = Next(Muzzle);
        SwapHead(S,Hook(S.Tag.Identity));
        S.PaidM = std::max((Distance-Run)*.01,S.PaidM-Run*.01);
        if (!Cord->Recall(S).Ok) Finish(ECue::Returned);
    }
};
}
