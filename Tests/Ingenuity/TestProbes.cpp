#include "WorkshopDrive.h"
#include "Probes.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;

#define EXPECT_PROBE(X) do { if (!(X)) { std::fprintf(stderr,"Probe line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

static bool Near(double A,double B) {return std::abs(A-B)<1.e-8;}

struct Fixture
{
    std::unique_ptr<Workbench> Host=std::make_unique<Workbench>();
    Workbench& W=*Host;
    Grant Edit{101,202,Access::Edit},Look{101,202,Access::Inspect};
    Probes Meter;
    Id Generator=0;
    Fixture()
    {
        W.Refresh(Edit);
        Act(Operation::Starter);
        Generator=W.C.Built.Parts[7].Id;
        EXPECT_PROBE(W.C.Built.Parts[7].Type==Kind::Generator);
    }
    void Act(Operation Op,Id Target=0)
    {
        EXPECT_PROBE(W.Act(Edit,W.View.Seen,Op,Target).Status==Result::Committed);
    }
    Id Fit(const Request& Q)
    {
        const auto P=W.Preview(Edit,W.View.Seen,Q);
        EXPECT_PROBE(P.State.Status==Result::Preview);
        EXPECT_PROBE(W.Submit(Edit,P.Key).Status==Result::Committed);
        return P.Item;
    }
    Id Add(Kind K,Vec Position)
    {
        auto P=Make(K);
        P.Pos=Position;
        return Fit(Placement{P});
    }
    void Advance(int Steps)
    {
        for (int I=0;I<Steps;++I) W.Advance(Edit,1./120.);
        EXPECT_PROBE(!W.C.Power.Trip);
    }
    void Place(ProbeSide Side,Id Owner,int Pin)
    {
        EXPECT_PROBE(Meter.Place(Look,W.C,W.Blade,W.View.Seen,Side,Owner,Pin).Status==Result::Committed);
    }
    void Across(Id Owner)
    {
        Place(ProbeSide::Red,Owner,0);
        Place(ProbeSide::Black,Owner,1);
    }
    ProbeSample Read(double Range=60.)
    {
        return Meter.Read(Look,W.C,W.Blade,W.View.Seen,Range);
    }
    double Volts()
    {
        const auto S=Read();
        EXPECT_PROBE(S.Status==ProbeStatus::Reading && S.State.Status==Result::Available && S.Volts);
        return *S.Volts;
    }
};

static void Contacts()
{
    Fixture F;
    auto& W=F.W;
    const auto Loose=F.Add(Kind::Lamp,{33.,-165.,206.});
    const auto Spare=F.Add(Kind::Lamp,{33.,-100.,206.});
    EXPECT_PROBE(F.Read().Status==ProbeStatus::Disconnected);
    F.Place(ProbeSide::Red,Spare,0);
    EXPECT_PROBE(!F.Read().Volts && F.Read().Red.Owner==Spare);
    F.Place(ProbeSide::Black,Loose,1);
    EXPECT_PROBE(F.Read().Status==ProbeStatus::Floating && !F.Read().Volts);
    F.Place(ProbeSide::Black,Spare,0);
    EXPECT_PROBE(F.Volts()==0.);
    F.Across(Spare);
    EXPECT_PROBE(F.Volts()==0.); // Unpowered, but the filament joins these posts.
    const auto Before=F.Read();
    const auto Old=W.View.Seen;
    const auto PlaceBad=[&](Id Item,int Pin)
    {
        const auto R=F.Meter.Place(F.Look,W.C,W.Blade,Old,ProbeSide::Red,Item,Pin);
        EXPECT_PROBE(R.Why==Reason::BadPost && F.Read().Red.Owner==Spare && F.Read().Red.Pin==0);
    };
    PlaceBad(0,0);
    PlaceBad(W.C.Built.Parts[0].Id,0);
    PlaceBad(Loose,2);
    PlaceBad(Loose,-1);
    EXPECT_PROBE(F.Read(0.).Status==ProbeStatus::Invalid);
    EXPECT_PROBE(!F.Read(std::numeric_limits<double>::quiet_NaN()).Volts);
    EXPECT_PROBE(F.Meter.Read({},W.C,W.Blade,Old).State.Status==Result::Unavailable);
    auto Changed=W.C.Built.Parts[W.C.Built.Index(Spare)];
    Changed.Pos.Y+=5.;
    F.Fit(Placement{Changed});
    EXPECT_PROBE(F.Meter.Read(F.Look,W.C,W.Blade,Old).State.Why==Reason::Stale);
    EXPECT_PROBE(F.Meter.Place(F.Look,W.C,W.Blade,Old,ProbeSide::Red,Loose,0).Why==Reason::Stale);
    const auto After=F.Read();
    EXPECT_PROBE(After.Red.Owner==Spare && After.Black.Owner==Spare && After.Volts==0.);
    EXPECT_PROBE(Near(After.Red.CentreCm.Y-Before.Red.CentreCm.Y,5.));
    EXPECT_PROBE((After.Black.CentreCm-Changed.Post(1)).Norm()<1.e-8);

    // Removing an earlier owner compacts the array. A later insertion
    // reuses its storage slot but must not inherit the previous clips.
    const auto Slot=W.C.Built.Index(Spare);
    F.Act(Operation::Remove,Loose);
    EXPECT_PROBE(W.C.Built.Index(Spare)==Slot-1 && F.Read().Red.Owner==Spare);
    F.Act(Operation::Remove,Spare);
    const auto New=F.Add(Kind::Lamp,Changed.Pos);
    EXPECT_PROBE(New!=Spare && W.C.Built.Index(New)==Slot-1);
    EXPECT_PROBE(F.Read().Status==ProbeStatus::Disconnected && !F.Read().Red.Owner && !F.Read().Black.Owner);
    F.Across(New);
    for (const Grant Other:{Grant{101,303,Access::Inspect},Grant{102,202,Access::Inspect}})
    {
        const auto View=Observe(Other,W.C,W.Blade);
        const auto Rebound=F.Meter.Read(Other,W.C,W.Blade,View.Seen);
        EXPECT_PROBE(Rebound.State.Why==Reason::Stale && !Rebound.Volts && !Rebound.Red.Owner);
    }
    ++F.Look.Binding;
    const auto View=Observe(F.Look,W.C,W.Blade);
    EXPECT_PROBE(F.Meter.Place(F.Look,W.C,W.Blade,View.Seen,ProbeSide::Black,New,1).Status==Result::Committed);
    const auto One=F.Meter.Read(F.Look,W.C,W.Blade,View.Seen);
    EXPECT_PROBE(One.Status==ProbeStatus::Disconnected && One.Black.Owner==New && !One.Red.Owner);
}

static void Passive()
{
    Fixture F;
    auto& W=F.W;
    const auto S=F.Add(Kind::Switch,{33.,55.,205.});
    const auto Lamp=F.Add(Kind::Lamp,{33.,125.,145.});
    const auto Feed=F.Fit(Wire{0,F.Generator,S,0,0});
    F.Fit(Wire{0,Lamp,S,0,1});
    F.Fit(Wire{0,Lamp,F.Generator,1,1});
    F.Across(S);
    EXPECT_PROBE(F.Volts()==0.);
    F.Act(Operation::Crank);
    F.Advance(180);
    const auto Speed=W.View.Inspect(F.Generator).Measures.RadPerSec;
    EXPECT_PROBE(Speed && *Speed>0. && Near(F.Volts(),Copper::EmfPerRadS*(*Speed)));
    const double Open=F.Volts();
    F.Act(Operation::Switch,S);
    F.Advance(1);
    EXPECT_PROBE(W.Blade.Pending && F.Volts()>.9*Open);
    F.Advance(179);
    const auto Current=W.View.Inspect(F.Generator).Measures.GeneratorA;
    EXPECT_PROBE(Current && *Current>0. && Near(F.Volts(),*Current*Copper::SwitchOhm));
    const auto State=W.View.Seen;
    const auto Cables=W.C.Built.Cables;
    const auto Energy=W.C.Power.LightJ;
    const auto Watts=W.View.Inspect(Lamp).Measures.LampW;
    F.Across(Lamp);
    const auto V=F.Volts();
    EXPECT_PROBE(V>0. && Watts && Near(V*V/Copper::LampOhm,*Watts));
    EXPECT_PROBE(F.Read(V*.5).Status==ProbeStatus::Overrange && !F.Read(V*.5).Volts);
    F.Place(ProbeSide::Red,Lamp,1);
    EXPECT_PROBE(F.Volts()==0.);
    F.Place(ProbeSide::Black,Lamp,0);
    EXPECT_PROBE(Near(F.Volts(),-V));
    F.Place(ProbeSide::Red,F.Generator,0);
    F.Place(ProbeSide::Black,S,0);
    const auto Cable=MeasureLead(F.Look,W.C,W.Blade,State,Feed);
    EXPECT_PROBE(Cable.DropV && *Cable.DropV>0. && Near(F.Volts(),*Cable.DropV));
    F.Meter.Lift(ProbeSide::Red);
    EXPECT_PROBE(F.Read().Status==ProbeStatus::Disconnected && F.Read().Black.Owner==S);
    F.Meter.Clear();
    EXPECT_PROBE(!F.Read().Black.Owner && !F.Read().Volts);
    EXPECT_PROBE(State==Detail::Mark(F.Look,W.C) && W.C.Power.LightJ==Energy && W.C.Built.Cables==Cables);
}

static void Active(int Reverse)
{
    Fixture F;
    auto& W=F.W;
    const auto S=F.Add(Kind::Switch,{33.,65.,190.});
    F.Add(Kind::Bearing,{35.,130.,142.});
    F.Add(Kind::Shaft,{0.,130.,142.});
    const auto Motor=F.Add(Kind::Motor,{-27.,130.,142.});
    F.Add(Kind::Flywheel,{17.,130.,142.});
    F.Fit(Wire{0,F.Generator,S,0,0});
    F.Fit(Wire{0,S,Motor,1,Reverse});
    F.Fit(Wire{0,Motor,F.Generator,1-Reverse,1});
    F.Across(Motor);
    EXPECT_PROBE(F.Volts()==0.);
    F.Act(Operation::Switch,S);
    F.Advance(120);
    F.Act(Operation::Crank);
    F.Advance(360);
    const auto Read=W.View.Inspect(Motor).Measures;
    EXPECT_PROBE(Read.MotorV && Read.MotorA && Near(*Read.MotorV,F.Volts()));
    EXPECT_PROBE(Reverse ? F.Volts()<0. : F.Volts()>0.);
    EXPECT_PROBE(Near(F.Volts(),MotorCircuit::K*W.C.Power.RotorRadS+MotorCircuit::Ohms*(*Read.MotorA)));
    F.Act(Operation::Switch,S);
    F.Advance(60);
    EXPECT_PROBE(!W.Blade.Pending && std::abs(W.C.Power.RotorRadS)>0.);
    EXPECT_PROBE(Near(F.Volts(),MotorCircuit::K*W.C.Power.RotorRadS));
    const auto StampNow=W.View.Seen;
    W.C.Power.Overcurrent=true;
    EXPECT_PROBE(F.Read().Status==ProbeStatus::Invalid && !F.Read().Volts);
    W.C.Power.Overcurrent=false;
    W.C.Power.RotorRadS=std::numeric_limits<double>::infinity();
    EXPECT_PROBE(!F.Meter.Read(F.Look,W.C,W.Blade,StampNow).Volts);
}

int main()
{
    Contacts();
    Passive();
    Active(0);
    Active(1);
    std::puts("PASS signed probes, passive drops, floating and detached clips, moves, no slot reuse, motor back EMF");
}
