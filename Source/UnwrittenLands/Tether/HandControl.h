#pragma once

#if defined(TETHER_PORTABLE_DRIVE)
#include "LineDrive.h"
#else
#include "../Engineering/LineDrive.h"
#endif
#include "Action.h"

namespace Tether
{
// Device-side controls for one admitted catch. No drive execution, motion,
// work reservation, or attachment permission here. Construct a fresh control
// at latch. Core owns neutral input admission and the current equipment token.
class FHandControl
{
    using Stamp = Ingenuity::LineV1::Stamp;
    using Command = Ingenuity::LineV1::Command;
    using Response = Ingenuity::LineV1::Response;
    using State = Ingenuity::LineV1::State;
    using Phase = Ingenuity::LineV1::Phase;
    using Profile = Ingenuity::LineV1::Profile;
public:
    struct FReading
    {
        Stamp Accepted{};
        Response Status = Response::Unavailable;
        double DrumRadians = 0., SpeedRadS = 0., TensionN = 0., Needle = 0.;
        double Brace = 0., ClickPitch = 0.;
        bool Braked = false, Stalled = false, Click = false;
    };

    bool Arm(const Stamp& Latch, const Profile& Motor, double SupportN)
    {
        using namespace Ingenuity;
        // The T01 light lip is NOT a rated lift anchor. In addition to
        // this guard the host must validate dynamic reactions every step.
        if (Used || !LineV1::Detail::Valid(Latch.Identity) || !Latch.Step || !Latch.Route ||
            !Motor.Valid() || std::abs(Motor.RadiusM*100.-DrumRadiusCm)>1.e-9 ||
            !Flex::ContactDetail::FiniteCm(SupportN) || SupportN < Motor.BrakeN)
            return false;
        Used = Active = true;
        Drive = Motor;
        Gauge.Accepted = Latch;
        Gauge.Braked = true;
        return true;
    }
    void Focus(bool Value)
    {
        Focused = Value && Active;
        if (!Focused) Brake();
    }
    void ToggleMode(bool Value)
    {
        if (Toggle!=Value) Brake();
        Toggle = Value;
    }
    void Trigger(bool Down) { Edge(Down,Primary,Command::Wind); }
    void PayOut(bool Down) { Edge(Down,Descent,Command::PayOut); }
    void Brake()
    {
        Request = Command::Brake;
        TrimSeconds = 0.;
    }
    // One detent gives at most 125 ms of commanded travel. Additional
    // detents refresh, never queue. Only accepted substeps consume it.
    bool Trim(int Sign)
    {
        if (!Active || !Focused || Primary || Descent || (Sign!=1 && Sign!=-1)) return false;
        Request = Sign>0 ? Command::Wind : Command::PayOut;
        TrimSeconds = .125;
        return true;
    }
    // True means the owner must detach now, including when focus is lost
    // or a proposal is in flight. A future receipt cannot revive this grant.
    bool Release()
    {
        if (!Active) return false;
        Active = false;
        Focus(false);
        const auto Last = Gauge.Accepted;
        Gauge = {};
        Gauge.Accepted = Last;
        return true;
    }

    bool Prepare(Ingenuity::LineV1::Frame& Step, const State& Rope) const
    {
        Step.Intent = Command::Brake;
        if (!Active || Rope.Mode!=Phase::Latched || Rope.Current.Tag!=Gauge.Accepted ||
            Step.Tag.Identity!=Gauge.Accepted.Identity || Step.Tag.Route!=Gauge.Accepted.Route ||
            Step.Tag.Step<=Gauge.Accepted.Step || Ingenuity::LineV1::Steps(Step.Seconds)!=1)
            return false;
        if (Focused && Step.PathClear && (TrimSeconds<=0. || Step.Seconds<=TrimSeconds+1.e-10))
            Step.Intent = Request;
        return true;
    }

    // Supply the exact receipt consumed by a successful Drive::Commit.
    // Cancel and retry can issue two otherwise identical proposals at
    // the same step. Only the accepted ticket may move the drum.
    bool Observe(const Ingenuity::LineV1::Proposal& Applied,
                 const Ingenuity::LineV1::Acceptance& Receipt,
                 const State& Rope, const Ingenuity::LineV1::Ledger& Book)
    {
        using namespace Ingenuity;
        const auto& Tag = Rope.Current.Tag;
        if (!Active || !Applied.Ticket || Receipt.Tag!=Tag || Receipt.Ticket!=Applied.Ticket ||
            Applied.Tag!=Tag || Tag.Identity!=Gauge.Accepted.Identity ||
            Tag.Route!=Gauge.Accepted.Route || Tag.Step<=Gauge.Accepted.Step ||
            Book.Tag!=Tag || Book.Status!=Applied.Status) return false;
        if (Applied.EndsLine() && Rope.Mode==Phase::Released)
        {
            Release();
            Gauge.Accepted = Tag;
            Gauge.Status = Book.Status;
            return true;
        }
        if (Rope.Mode!=Phase::Latched || Applied.EndsLine() || Book.Status==Response::Unavailable ||
            Applied.PaidM!=Rope.Current.PaidM || Applied.TensionN!=Book.TensionN ||
            !(Applied.Seconds>0. && Applied.Seconds<=LineV1::MaxStepS+1.e-10) ||
            !Flex::ContactDetail::FiniteCm(Book.PhaseRad) || !Flex::ContactDetail::FiniteCm(Book.RateRadS) ||
            !Flex::ContactDetail::FiniteCm(Book.TensionN) || Book.TensionN<0. ||
            Book.TensionN>Drive.BrakeN || !(Book.LoadFraction>=0. && Book.LoadFraction<=1.))
            return false;
        const double Change = Book.PhaseRad-Gauge.DrumRadians;
        Gauge.Accepted = Tag;
        Gauge.Status = Book.Status;
        Gauge.DrumRadians = Book.PhaseRad;
        Gauge.SpeedRadS = Book.RateRadS;
        Gauge.TensionN = Book.TensionN;
        Gauge.Needle = Book.LoadFraction;
        Gauge.Brace = std::sqrt(Gauge.Needle);
        Gauge.Stalled = Book.Status==Response::Stalled;
        Gauge.Braked = Book.Status!=Response::Winding && Book.Status!=Response::Lowering;

        // One pawl click per tooth, coalesced when a step spans several.
        // A slow, loaded drum sounds lower. A locked brake is silent.
        constexpr double Tooth = 2.*std::numbers::pi/12.;
        Pawl += std::abs(Change);
        Gauge.Click = !Gauge.Braked && Pawl>=Tooth;
        if (Gauge.Click) Pawl = std::fmod(Pawl,Tooth);
        Gauge.ClickPitch = Gauge.Click ? .82+.38*std::min(1.,std::abs(Book.RateRadS)/Drive.FreeRadS)
            -.18*Gauge.Needle : 0.;
        if (TrimSeconds>0.)
        {
            TrimSeconds -= Applied.Seconds;
            if (TrimSeconds<=1.e-10) Brake();
        }
        if (Gauge.Stalled || Book.Status==Response::EndStop) Brake();
        return true;
    }
    const FReading& Read() const { return Gauge; }
    bool Armed() const { return Active; }

private:
    void Edge(bool Down, bool& Held, Command Action)
    {
        if (Held==Down) return;
        Held = Down;
        if (!Active || !Focused || (Primary && Descent)) { Brake(); return; }
        if (!Down)
        {
            if (!Toggle && Request==Action) Brake();
            return;
        }
        TrimSeconds = 0.;
        Request = Toggle && Request==Action ? Command::Brake : Action;
    }
    Profile Drive{};
    FReading Gauge{};
    Command Request = Command::Brake;
    bool Active = false, Used = false, Focused = false, Toggle = false;
    bool Primary = false, Descent = false;
    double TrimSeconds = 0., Pawl = 0.;
};
}
