#pragma once

#include "../Tether/HandControl.h"
#include "GrappleTravel.h"

// Authority only. A is a translating character capsule and B is a fixed
// rated support. A moving body or a rotating offset needs another owner.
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
    bool TookSlackAtRest=false;
    double TravelStop=0.;
    double Used=0.;

    static bool Rated(const Clearance& Seat,double Force,double Shock)
    {
        return Seat.Current && Ingenuity::Flex::ContactDetail::FiniteCm(Seat.ContinuousN) &&
            Ingenuity::Flex::ContactDetail::FiniteCm(Seat.CatchNs) &&
            Seat.ContinuousN>=Force && Seat.CatchNs>=Shock;
    }
public:
    bool Begin(L::Line& Cable,const L::Profile& Profile,const Clearance& Seat,bool Assisted=false)
    {
        const auto& Snapshot=Cable.Read();
        if (Open || Snapshot.Mode!=L::Phase::Latched || Snapshot.Current.B!=Seat.Anchor ||
            !Rated(Seat,Profile.BrakeN,Profile.CatchLimitNs) ||
            !Lever.Arm(Snapshot.Current.Tag,Profile,Seat.ContinuousN)) return false;
        if (!Motor.Attach(Cable,Profile).Ok) { Lever.Release(); return false; }
        Support=Seat.Anchor;
        HoldN=Profile.BrakeN;
        TravelStop=Assisted ? Profile.MinimumM : 0.;
        ImpactNs=Profile.CatchLimitNs;
        Open=true;
        return true;
    }
    void Input(bool Focus,bool Wind,bool Lower)
    {
        Lever.Focus(Focus);
        if (TravelStop>0. && Wind && !Lower)
        {
            Lever.PayOut(false);
            Lever.Trigger(false);
        }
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

    // Restore exact 120 Hz multiples only when the engine's float is the
    // correctly rounded representation. Never accept a larger hitch.
    static double FrameSeconds(float Elapsed)
    {
        if (!(Elapsed>0.f && double(Elapsed)<=.2)) return double(Elapsed);
        const double Rounded=std::round(double(Elapsed)/L::MaxStepS)*L::MaxStepS;
        return float(Rounded)==Elapsed ? Rounded : double(Elapsed);
    }

    // One engine interval can straddle a taut contact. Carry forward only
    // accepted time. A hitch outside Drive's domain must end the transfer.
    template<class Advance>
    Outcome Interval(double Seconds,Advance&& Next)
    {
        const int Count=L::Steps(Seconds);
        if (!Open || !Count) return Outcome::Invalid;
        // Split only the slot containing contact. Redistributing its tail
        // over the whole render frame changes acceleration with frame rate.
        const double Slot=Seconds/Count;
        int Pass=0;
        for (int Index=0;Index<Count;++Index)
        {
            double Left=Slot;
            while (Left>=1.e-6)
            {
                if (++Pass>48) return Outcome::Invalid;
                Used=0.;
                const Outcome Result=Next(Left);
                if (Result!=Outcome::Accepted) return Result;
                if (!(Used>0. && Used<=Left+1.e-10)) return Outcome::Invalid;
                Left-=Used;
            }
        }
        return Outcome::Accepted;
    }
    const L::Ledger& Read() const { return Motor.Read(); }

    // The floor supplies the static reaction while the user winds a slack
    // shot from rest. FirstContact in the shared drive ends this interval
    // at the exact taut time. Re-read the capsule before spending the rest.
    static void RestOnFloor(L::Frame& F,const L::State& Rope,bool Supported)
    {
        if (Supported && Rope.SlackM>1.e-9 && F.A.Motion==L::Mobility::Free &&
            F.A.VelocityMs==L::Point{} && F.A.OmegaRadS==L::Point{})
        {
            F.A.Motion=L::Mobility::Blocked;
            F.A.InverseKg=0.;
            F.A.AccelerationMs2={};
        }
    }

    // One synchronous game-thread transaction per substep. The caller owns
    // the reservation for AvailableJ. Stage must sweep the actual capsule
    // and the new span, defer overlap events, and reserve the exact debit.
    // Its scope rolls back any partial move unless Accept() seals it. Never
    // add ImpulseNs again after applying the supplied final velocity.
    template<class Owner>
    Outcome Step(L::Line& Cable,L::Frame F,const Clearance& Seat,Owner& Movement)
    {
        Used=0.;
        if (!Open || F.GroundJoin.Requested() || Cable.Read().Mode!=L::Phase::Latched || Cable.Read().Current.Tag!=Read().Tag ||
            F.Tag.Identity!=Read().Tag.Identity || F.Tag.Route!=Read().Tag.Route ||
            F.Tag.Step<=Read().Tag.Step) return Outcome::Invalid;
        if (!Rated(Seat,HoldN,ImpactNs) || Seat.Anchor!=Support || F.B.Mount!=Support ||
            F.B.Motion!=L::Mobility::Fixed || (F.A.Motion!=L::Mobility::Free &&
                !(F.A.Motion==L::Mobility::Blocked && Cable.Read().SlackM>1.e-9)) ||
            F.A.OmegaRadS!=L::Point{} || F.A.InvPrincipal!=L::Point{} ||
            !F.PathClear || !Lever.Prepare(F,Cable.Read()))
            return Release(Cable) ? Outcome::Released : Outcome::Invalid;

        if (TravelStop>0.) Travel::Guide(F,TravelStop);
        const auto Plane=F.GroundNormal;
        // FirstContact can end take-up at full spindle speed with stationary
        // feet. Let the existing brake absorb that spin at the contact before
        // restarting a held wind from rest. Never apply it on a free swing.
        if (TookSlackAtRest && (TravelStop>0. || Plane!=L::Point{}) && F.A.VelocityMs==L::Point{} &&
            Cable.Read().SlackM<=1.e-9 && F.Intent==L::Command::Wind)
            F.Intent=L::Command::Brake;
        auto P=Motor.Propose(Cable,F);
        if (P.GroundLifted)
        {
            // A separating contact cannot supply a tensile floor reaction.
            // The rejected ground attempt must not reserve a ticket.
            if (P.Ticket || Plane==L::Point{} || P.Status!=L::Response::Unavailable)
                return Release(Cable) ? Outcome::Released : Outcome::Invalid;
            F.GroundNormal={};
            P=Motor.Propose(Cable,F);
            // After the initial catch the point acceleration is constant
            // within the step. A positive departure and positive terminal
            // displacement exclude an intervening return through the plane.
            const auto Depart=F.A.VelocityMs+P.A.CatchNs*F.A.InverseKg;
            if (P.GroundLifted || P.A.GroundNs!=L::Point{} || !(Depart.Dot(Plane)>=-1.e-10) ||
                !(P.A.TravelM.Dot(Plane)>0.))
                return Release(Cable) ? Outcome::Released : Outcome::Invalid;
        }
        // Exactly one optional re-proposal. A crease never splits the
        // clock, advances the line twice, or consumes a second reservation.
        bool Retry=false;
        for (;;)
        {
            if (Retry)
            {
                P=Motor.Propose(Cable,F);
                if (!P.Ticket || P.GroundLifted || P.EndsLine() || P.A.JoinImpactNs==L::Point{})
                {
                    if (P.Ticket && !Motor.Cancel(P.Tag,P.Ticket).Ok) return Outcome::Invalid;
                    Lever.Brake();
                    return Outcome::Blocked;
                }
            }
            if (!P.Ticket || P.EndsLine() || P.TensionN>Seat.ContinuousN ||
                P.B.CatchNs.Size()>Seat.CatchNs || P.InputJ>F.AvailableJ ||
                (F.A.Motion==L::Mobility::Blocked && (P.A.TravelM!=L::Point{} ||
                    P.A.ImpulseNs!=L::Point{} || P.InputJ<0. || P.TensionN!=0.)))
                return Release(Cable) ? Outcome::Released : Outcome::Invalid;
            // The ground bears the foot, never the hold at B. Apply each
            // accepted impulse once. Preserve the ordinary free-body expression.
            const auto Impulse=F.GroundNormal==L::Point{} ? P.A.ImpulseNs : P.A.ImpulseNs+P.A.GroundNs;
            const auto VelocityCmS=(F.A.VelocityMs+F.A.AccelerationMs2*P.Seconds+
                Impulse*F.A.InverseKg)*100.;
            const auto DeltaCm=P.A.TravelM*100.;
            auto Trial=Movement.Stage(P,DeltaCm,VelocityCmS);
            if (!Trial.Exact() || !Open || Cable.Read().Mode!=L::Phase::Latched || Cable.Read().Current.Tag!=Read().Tag)
            {
                // An emergency release inside Stage has already cleared the
                // ticket. Drop both swept legs without retrying the line.
                if (!Open) return Outcome::Released;
                if (!Motor.Cancel(P.Tag,P.Ticket).Ok) return Outcome::Invalid;
                if constexpr (requires {Trial.Crossing(F,P);})
                {
                    // This trial only discovered the next face. Its deferred
                    // movement rolls back on continue, before a second proposal.
                    if (!Retry && Open && P.TensionN==0. && P.A.ImpulseNs==L::Point{} &&
                        Cable.Read().Mode==L::Phase::Latched && Cable.Read().Current.Tag==Read().Tag &&
                        Cable.Read().SlackM>1.e-9 && F.GroundNormal!=L::Point{})
                    {
                        F.GroundJoin=Trial.Crossing(F,P);
                        if (F.GroundJoin.Requested()) {Retry=true;continue;}
                    }
                }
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
            TookSlackAtRest=F.A.Motion==L::Mobility::Blocked && Cable.Read().SlackM<=1.e-9 &&
                P.RateMs>0.;
            Used=P.Seconds;
            Trial.Accept();
            if (!Open) return Outcome::Released;
            if (!Gauge) return Release(Cable) ? Outcome::Released : Outcome::Invalid;
            return Outcome::Accepted;
        }
    }
};
}
