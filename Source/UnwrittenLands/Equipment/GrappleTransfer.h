#pragma once

#include "../Tether/HandControl.h"

// Authority only. A is a translating character capsule and B is a fixed
// terrain support. A moving body or a rotating offset needs another owner.
namespace GrappleMovement
{
namespace L = Ingenuity::LineV1;
struct Clearance
{
    L::End Anchor{};
    double ContinuousN=0., CatchNs=0.;
    bool Current=false;
};
enum class Outcome { Invalid, Blocked, Accepted, Released };

class Transfer
{
    L::Drive Motor;
    Tether::FHandControl Lever;
    L::End Support{};
    double HoldN=0., ImpactNs=0.;
    bool Open=false;
    double Used=0.;

    static bool Rated(const Clearance& Seat,double Force,double Shock)
    {
        return Seat.Current && Ingenuity::Flex::ContactDetail::FiniteCm(Seat.ContinuousN) &&
            Ingenuity::Flex::ContactDetail::FiniteCm(Seat.CatchNs) &&
            Seat.ContinuousN>=Force && Seat.CatchNs>=Shock;
    }
public:
    bool Begin(L::Line& Cable,const L::Profile& Profile,const Clearance& Seat)
    {
        const auto& Snapshot=Cable.Read();
        if (Open || Snapshot.Mode!=L::Phase::Latched || Snapshot.Current.B!=Seat.Anchor ||
            !Rated(Seat,Profile.BrakeN,Profile.CatchLimitNs) ||
            !Lever.Arm(Snapshot.Current.Tag,Profile,Seat.ContinuousN)) return false;
        if (!Motor.Attach(Cable,Profile).Ok) { Lever.Release(); return false; }
        Support=Seat.Anchor;
        HoldN=Profile.BrakeN;
        ImpactNs=Profile.CatchLimitNs;
        Open=true;
        return true;
    }
    void Input(bool Focus,bool Wind,bool Lower)
    {
        Lever.Focus(Focus);
        Lever.Trigger(Wind);
        Lever.PayOut(Lower);
    }
    bool Release(L::Line& Cable)
    {
        if (!Open || !Motor.Release(Cable,Cable.Read().Current.Tag).Ok) return false;
        Lever.Release();
        Open=false;
        return true;
    }
    double ConsumedSeconds() const {return Used;}
    const L::Ledger& Read() const { return Motor.Read(); }

    // One synchronous game-thread transaction per substep. The caller owns
    // the reservation for AvailableJ. Stage must sweep the actual capsule
    // and the new span, defer overlap events, and reserve the exact debit.
    // Its scope rolls back any partial move unless Accept() seals it. Never
    // add ImpulseNs again after applying the supplied final velocity.
    template<class Owner>
    Outcome Step(L::Line& Cable,L::Frame F,const Clearance& Seat,Owner& Movement)
    {
        Used=0.;
        if (!Open || Cable.Read().Mode!=L::Phase::Latched || Cable.Read().Current.Tag!=Read().Tag ||
            F.Tag.Identity!=Read().Tag.Identity || F.Tag.Route!=Read().Tag.Route ||
            F.Tag.Step<=Read().Tag.Step) return Outcome::Invalid;
        if (!Rated(Seat,HoldN,ImpactNs) || Seat.Anchor!=Support || F.B.Mount!=Support ||
            F.B.Motion!=L::Mobility::Fixed || F.A.Motion!=L::Mobility::Free ||
            F.A.OmegaRadS!=L::Point{} || F.A.InvPrincipal!=L::Point{} ||
            !F.PathClear || !Lever.Prepare(F,Cable.Read()))
            return Release(Cable) ? Outcome::Released : Outcome::Invalid;

        const auto P=Motor.Propose(Cable,F);
        if (!P.Ticket || P.EndsLine() || P.TensionN>Seat.ContinuousN ||
            P.B.CatchNs.Size()>Seat.CatchNs || P.InputJ>F.AvailableJ)
            return Release(Cable) ? Outcome::Released : Outcome::Invalid;
        const auto VelocityCmS=(F.A.VelocityMs+F.A.AccelerationMs2*P.Seconds+
            P.A.ImpulseNs*F.A.InverseKg)*100.;
        const auto DeltaCm=P.A.TravelM*100.;
        auto Trial=Movement.Stage(P,DeltaCm,VelocityCmS);
        if (!Trial.Exact() || !Open || Cable.Read().Mode!=L::Phase::Latched || Cable.Read().Current.Tag!=Read().Tag)
        {
            Motor.Cancel(P.Tag,P.Ticket);
            Lever.Brake();
            return Open ? Outcome::Blocked : Outcome::Released;
        }
        const L::Acceptance Receipt{P.Tag,P.Ticket,P.A,P.B,P.InputJ};
        if (!Motor.Commit(Cable,Receipt).Ok)
        {
            Motor.Cancel(P.Tag,P.Ticket);
            return Release(Cable) ? Outcome::Released : Outcome::Invalid;
        }
        // Capture the gauge before deferred callbacks can issue release.
        const bool Gauge=Lever.Observe(P,Receipt,Cable.Read(),Motor.Read());
        Used=P.Seconds;
        Trial.Accept();
        if (!Open) return Outcome::Released;
        if (!Gauge) return Release(Cable) ? Outcome::Released : Outcome::Invalid;
        return Outcome::Accepted;
    }
};
}
