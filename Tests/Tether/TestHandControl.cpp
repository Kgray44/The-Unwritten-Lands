// Controls and accepted feedback only. No player, equipment bindings,
// production power, landing, or collision proof in this test.
#include "../../Source/UnwrittenLands/Tether/HandControl.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace L = Ingenuity::LineV1;
using Tether::FHandControl;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

// Rescale the Ingenuity fixture's angular speed and torque for the actual
// 28 mm drum. Hold line speed and ideal pull constant. Synthetic store only.
constexpr double DrumPitch = Tether::DrumRadiusCm*.01;
constexpr L::Profile TestMotor{DrumPitch,110.*DrumPitch/.05,3./DrumPitch,1500.,.8,3200.,450.,2.4,1.,.1};
constexpr double Weight = 80.*9.80665;

struct Stand
{
    L::Line Rope;
    L::Drive Winch;
    FHandControl Lever;
    L::Body Load{}, Anchor{};
    double Store = 50000.;

    Stand()
    {
        Load.Mount={1,4,1,{},{}};
        Load.Motion=L::Mobility::Free;
        Load.AccelerationMs2={0.,0.,-9.80665};
        Load.InverseKg=1./80.;
        Anchor.Mount={2,1,7,{},{0.,0.,400.}};
        Anchor.Motion=L::Mobility::Fixed;
        L::Sample S{{{77,0,1,55,1},1,1},Load.Mount,Anchor.Mount,4.};
        CHECK(Rope.Create(S,24.).Ok);
        ++S.Tag.Step;
        CHECK(Rope.Latch(S).Ok && Winch.Attach(Rope,TestMotor).Ok);
        CHECK(!Lever.Arm(S.Tag,TestMotor,25.)); // T01 surface
        auto Mismatch=TestMotor;
        Mismatch.RadiusM=.05;
        CHECK(!Lever.Arm(S.Tag,Mismatch,5000.));
        CHECK(Lever.Arm(S.Tag,TestMotor,5000.));
        Lever.Focus(true);
    }

    L::Frame Next(bool Clear=true)
    {
        auto Tag=Rope.Read().Current.Tag;
        ++Tag.Step;
        return {Tag,Load,Anchor,L::MaxStepS,Store,L::Command::Brake,Clear};
    }
    L::Proposal Request(L::Command Expected,bool Clear=true)
    {
        auto Step=Next(Clear);
        CHECK(Lever.Prepare(Step,Rope.Read()) && Step.Intent==Expected);
        const auto P=Winch.Propose(Rope,Step);
        CHECK(P.Ticket);
        return P;
    }
    void Apply(const L::Proposal& P,const L::Proposal* Cancelled=nullptr)
    {
        const L::Acceptance Receipt{P.Tag,P.Ticket,P.A,P.B,P.InputJ};
        CHECK(!Lever.Observe(P,Receipt,Rope.Read(),Winch.Read()));
        CHECK(Winch.Commit(Rope,Receipt).Ok);
        Store-=P.InputJ;
        Load.Mount=Rope.Read().Current.A;
        Load.VelocityMs=Load.VelocityMs+Load.AccelerationMs2*P.Seconds+P.A.ImpulseNs*Load.InverseKg;
        auto Stale=Winch.Read();
        --Stale.Tag.Step;
        if (Cancelled)
        {
            CHECK(Cancelled->Tag==P.Tag && Cancelled->Ticket!=P.Ticket);
            CHECK(Cancelled->PaidM==P.PaidM && Cancelled->TensionN==P.TensionN);
            CHECK(!Lever.Observe(*Cancelled,Receipt,Rope.Read(),Winch.Read()));
        }
        CHECK(!Lever.Observe(P,Receipt,Rope.Read(),Stale));
        CHECK(Lever.Observe(P,Receipt,Rope.Read(),Winch.Read()));
        CHECK(!Lever.Observe(P,Receipt,Rope.Read(),Winch.Read()));
        const auto& G=Lever.Read();
        CHECK(G.Accepted==P.Tag && G.Status==P.Status && G.TensionN==P.TensionN);
        CHECK(G.Brace>=0. && G.Brace<=1. && std::abs(G.Brace*G.Brace-G.Needle)<1.e-9);
    }
};

void Controls()
{
    using enum L::Command;
    Stand S;
    auto& Hand=S.Lever;
    S.Apply(S.Request(Brake));
    CHECK(Hand.Read().Braked && !Hand.Read().Click);
    CHECK(std::abs(Hand.Read().TensionN-Weight)<1.e-5);
    const double Start=S.Store;
    Hand.Trigger(true);
    unsigned Clicks=0;
    for (int I=0; I<60; ++I)
    {
        S.Apply(S.Request(Wind));
        const auto& G=Hand.Read();
        CHECK(!G.Braked && G.DrumRadians>0. && G.SpeedRadS>0.);
        CHECK(std::abs(G.DrumRadians*DrumPitch+S.Rope.Read().Current.PaidM-4.)<1.e-9);
        Clicks+=G.Click;
        CHECK(G.Click==(G.ClickPitch>0.));
    }
    CHECK(Clicks>0 && S.Store<Start);
    Hand.Trigger(false);
    S.Apply(S.Request(Brake));
    CHECK(Hand.Read().Braked && !Hand.Read().Click);
    Hand.PayOut(true);
    S.Apply(S.Request(PayOut));
    CHECK(Hand.Read().SpeedRadS<0.);
    Hand.Focus(false);
    S.Apply(S.Request(Brake));
    Hand.Focus(true);
    Hand.PayOut(true);
    S.Apply(S.Request(Brake)); // no buffered held descent
    Hand.PayOut(false);
    Hand.ToggleMode(true);
    Hand.Trigger(true); Hand.Trigger(false);
    S.Apply(S.Request(Wind));
    Hand.Trigger(true); Hand.Trigger(false);
    S.Apply(S.Request(Brake));
    Hand.ToggleMode(false);
    Hand.PayOut(true); Hand.Trigger(true);
    S.Apply(S.Request(Brake));
    Hand.PayOut(false); Hand.Trigger(false);
    CHECK(!Hand.Trim(2) && Hand.Trim(-1));
    const auto Cancelled=S.Request(PayOut);
    L::Acceptance Clamped{Cancelled.Tag,Cancelled.Ticket,Cancelled.A,Cancelled.B,Cancelled.InputJ};
    Clamped.A.TravelM.Z+=.001;
    const auto Before=S.Rope.Read();
    CHECK(!S.Winch.Commit(S.Rope,Clamped).Ok && S.Rope.Read()==Before);
    CHECK(S.Winch.Cancel(Cancelled.Tag,Cancelled.Ticket).Ok);
    CHECK(!Hand.Observe(Cancelled,Clamped,S.Rope.Read(),S.Winch.Read()));
    S.Apply(S.Request(PayOut),&Cancelled);
    for (int I=1; I<15; ++I) S.Apply(S.Request(PayOut));
    S.Apply(S.Request(Brake));
    CHECK(Hand.Trim(1));
    S.Apply(S.Request(Wind));
    Hand.Focus(false);
    CHECK(!Hand.Trim(1));
    S.Apply(S.Request(Brake));
    std::printf("PASS control, %.6f J debited, %u clicks, %.6f N held reading\n",
        Start-S.Store,Clicks,Hand.Read().TensionN);
}

void FailClosed()
{
    using enum L::Command;
    Stand S;
    auto& Hand=S.Lever;
    auto F=S.Next();
    F.Seconds=.25;
    CHECK(!Hand.Prepare(F,S.Rope.Read()) && F.Intent==Brake);
    F=S.Next();
    ++F.Tag.Identity.Generation;
    CHECK(!Hand.Prepare(F,S.Rope.Read()));
    S.Store=0.;
    Hand.Trigger(true);
    S.Apply(S.Request(Wind));
    CHECK(Hand.Read().Stalled && !Hand.Read().Click && Hand.Read().Braked);
    S.Apply(S.Request(Brake));
    S.Apply(S.Request(Brake,false));
    CHECK(!Hand.Armed() && Hand.Read().Status==L::Response::Obstructed);
    CHECK(!Hand.Release() && !Hand.Arm(S.Rope.Read().Current.Tag,TestMotor,4000.));

    Stand Race;
    Race.Lever.Trigger(true);
    const auto P=Race.Request(Wind);
    Race.Lever.Focus(false);
    CHECK(Race.Lever.Release() && !Race.Lever.Release());
    CHECK(Race.Winch.Release(Race.Rope,Race.Rope.Read().Current.Tag).Ok);
    const L::Acceptance Late{P.Tag,P.Ticket,P.A,P.B,P.InputJ};
    CHECK(!Race.Winch.Commit(Race.Rope,Late).Ok);
    CHECK(!Race.Lever.Observe(P,Late,Race.Rope.Read(),Race.Winch.Read()));
    CHECK(Race.Winch.Read().InputJ==0. && !Race.Rope.Read().Live());
}
}
int main()
{
    Controls();
    FailClosed();
}
