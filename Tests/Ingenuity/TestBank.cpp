#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <limits>

using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define CHECK_BANK(X) do {if (!(X)) { std::fprintf(stderr,"Bank %d: %s\n",__LINE__,#X); std::exit(1); }}while(false)

// Actual workbench proposals, delayed contacts and accepted wiring. No
// initial charge, no bypass of fits and no writes to the live store.
static double Cycle(int Hz,int Direction,bool InjectFault=false)
{
    auto Machine=std::make_unique<Workbench>();
    auto& W=*Machine;
    const Grant G{41,301,Access::Edit};
    W.Refresh(G);
    const auto& Seen=W.View.Seen;
    const auto& L=W.C.Built;
    const auto& M=W.C.Power;
    const auto& N=W.C.Network;
    auto Do=[&](Operation Op,Id Item=0)
    {
        const auto R=W.Act(G,Seen,Op,Item);
        if (R.Status!=Result::Committed) std::fprintf(stderr,"Action %d: %s\n",int(Op),R.Detail);
        CHECK_BANK(R.Status==Result::Committed);
    };
    auto Place=[&](Request Q)
    {
        const auto P=W.Preview(G,Seen,Q);
        if (P.State.Status!=Result::Preview) std::fprintf(stderr,"Part %d wire %d: %s\n",L.Count,L.Wires,P.State.Detail);
        CHECK_BANK(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        CHECK_BANK(W.Submit(G,P.Key).Status==Result::Rejected);
        return P.Item;
    };
    auto Add=[&](Kind Type,double X,double Y,double Z=142.)
    {
        auto P=Make(Type);
        P.Pos={X,Y,Z};
        return Place(Placement{P});
    };
    Do(Operation::Starter);
    const Id Gen=L.Parts[7].Id;
    const Id Charge=Add(Kind::Switch,33.,25.,232.);
    const Id Pack=Add(Kind::Battery,33.,65.);
    const Id Load=Add(Kind::Switch,33.,125.,190.);
    if (Direction) { Add(Kind::Bearing,35.,185.); Add(Kind::Shaft,0.,185.); Add(Kind::Flywheel,17.,185.); }
    const Id Device=Add(Direction ? Kind::Motor : Kind::Lamp,Direction ? -27. : 33.,185.);
    CHECK_BANK(Catalog.size()==16 && Catalog[12]==Kind::Battery && M.CellId==Pack);
    CHECK_BANK(W.Preview(G,Seen,Placement{Make(Kind::Battery)}).State.Status==Result::Rejected);
    W.ClearDraft();
    const auto& Housing=L.Parts[L.Index(Pack)];
    CHECK_BANK(Geometry(L,Housing).Count==2 && Housing.Radius==15. && Housing.Length==14.);
    for (int Pin=0;Pin<2;++Pin)
    {
        const Vec Eye{-590.,0.,163.};
        const auto Hit=Nearest(L,Eye,Housing.Post(Pin)-Eye);
        CHECK_BANK(Hit.Item==Pack && Hit.Pin==Pin);
    }
    Place(Wire{0,Gen,Charge,0,0});
    Place(Wire{0,Charge,Pack,1,0});
    Place(Wire{0,Pack,Gen,1,1});
    Place(Wire{0,Pack,Load,0,0});
    const int Positive=Direction<0 ? 1 : 0;
    Place(Wire{0,Load,Device,1,Positive});
    const Id Last=Place(Wire{0,Device,Pack,1-Positive,1});
    auto Sample=[&]()
    {
        const auto V=W.View.Inspect(Pack).Measures;
        CHECK_BANK(V.BatteryA && V.BatteryV && V.StoredJ && V.ChargePct && *V.StoredJ==M.StoredJ);
        CHECK_BANK(std::abs(*V.ChargePct-100.*M.StoredJ/Copper::PackDC::CapacityJ)<1.e-9);
        return V;
    };
    auto Frames=[&](int Count,bool Away=false)
    {
        for (int I=0;I<Count;++I)
        {
            const double Heat=M.HeatJ;
            W.Advance(Away ? Grant{} : G,1./Hz);
            CHECK_BANK(N.Valid && !M.Trip && M.HeatJ>=Heat-1.e-8);
            CHECK_BANK(M.StoredJ>=0. && M.StoredJ<=Copper::PackDC::CapacityJ && std::abs(M.Balance(N))<1.e-7);
        }
        if (Away) W.Refresh(G);
    };
    CHECK_BANK(!*Sample().StoredJ && !*Sample().BatteryA);
    Do(Operation::Switch,Load);
    Frames(Hz);
    CHECK_BANK(!M.Electric && !M.RotorRadS && !M.OutputW && !M.StoredJ);
    Do(Operation::Switch,Load);
    Frames(Hz);
    Do(Operation::Switch,Charge);
    Frames(Hz);
    Do(Operation::Crank);
    Frames(8*Hz);
    const auto Live=Sample();
    CHECK_BANK(*Live.StoredJ>0. && *Live.BatteryV>12. && *Live.BatteryA>0. && *Live.BatteryA<=4.);
    Frames(8*Hz);
    Do(Operation::Switch,Charge);
    Frames(Hz);
    Do(Operation::Crank);
    Frames(2*Hz);
    const double Saved=M.StoredJ,Input=M.InputJ;
    CHECK_BANK(!M.Turning && !M.Electric && Saved>*Live.StoredJ && !*Sample().BatteryA);
    if (InjectFault)
    {
        // Derate a link for one overloaded drive step. Throwing the
        // isolated load switch must still finish both strokes after trip.
        // A dedicated cycle preserves the live editor and its revision history.
        auto& F=W;
        CHECK_BANK(F.Act(G,F.View.Seen,Operation::Crank).Status==Result::Committed);
        F.C.Network.Rating.fill(1.e-9);
        F.Advance(G,1./60.);
        CHECK_BANK(F.C.Power.Trip && !F.C.Power.Overcurrent);
        for (bool Closed:{true,false})
        {
            CHECK_BANK(F.Act(G,F.View.Seen,Operation::Switch,Load).Status==Result::Committed);
            for (int I=0;I<60;++I) F.Advance(G,1./60.);
            CHECK_BANK(F.C.Built.Parts[F.C.Built.Index(Load)].Closed==Closed);
            CHECK_BANK(!F.Blade.Pending && !F.C.Power.Electric && F.C.Power.Trip);
            CHECK_BANK(F.C.Power.StoredJ==Saved && F.View.Write.Status==Result::Available);
        }
        return Saved;
    }
    const auto Before=Seen;
    CHECK_BANK(W.Act(G,Seen,Operation::Remove,Pack).Status==Result::Rejected && Seen==Before && M.StoredJ==Saved);
    Do(Operation::Remove,Last);
    CHECK_BANK(L.Wires==5 && !M.Electric && W.Act(G,Before,Operation::Undo).Status==Result::Rejected);
    Do(Operation::Undo); Do(Operation::Redo); Do(Operation::Undo);
    CHECK_BANK(L.Wires==6 && L.Cables[5].Id==Last && M.StoredJ==Saved && M.CellId==Pack);
    Do(Operation::Switch,Load);
    Frames(1);
    CHECK_BANK(W.Blade.Pending && M.StoredJ==Saved);
    Frames(3*Hz-1,true);
    const auto Supply=Sample(),Receiver=W.View.Inspect(Device).Measures;
    CHECK_BANK(*Supply.BatteryA<0. && *Supply.BatteryV<12. && M.StoredJ>0. && M.StoredJ<Saved && M.InputJ==Input);
    const auto Lead=MeasureLead(G,W.C,W.Blade,Seen,Last);
    CHECK_BANK(Lead.Amps && std::abs(*Lead.Amps+*Supply.BatteryA)<1.e-7 && M.Omega==0.);
    if (Direction)
    {
        CHECK_BANK(Receiver.MotorA && Receiver.MotorV && *Receiver.MotorA*Direction>0.);
        CHECK_BANK(M.RotorRadS*Direction>0. && M.WindingJ>0.);
    }
    else
    {
        CHECK_BANK(Receiver.LampW && *Receiver.LampW>10. && *Receiver.LampW<12.);
        CHECK_BANK(std::abs(*Receiver.LampW-Copper::LampOhm*(*Lead.Amps)*(*Lead.Amps))<1.e-7);
    }
    std::printf("Bank %d Hz direction %d charge %.8f J after 3s %.8f J input %.8f J lamp %.7f W rotor %.7f rad/s balance %.3g J\n",
        Hz,Direction,Saved,M.StoredJ,Input,M.OutputW,M.RotorRadS,M.Balance(N));
    Do(Operation::Switch,Load);
    Frames(Hz);
    const double Isolated=M.StoredJ;
    Frames(Hz,true);
    CHECK_BANK(M.StoredJ==Isolated && M.InputJ==Input && !*Sample().BatteryA);
    if (!Direction)
    {
        Do(Operation::Remove,Last);
        Do(Operation::Undo); Do(Operation::Redo); Do(Operation::Undo);
        CHECK_BANK(M.StoredJ==Isolated && M.StoredJ<Saved);
        // History cannot forget the charged identity even when the only
        // edit remaining on the stack would be the pack installation.
        auto Empty=L;
        CHECK_BANK(Empty.Remove(Pack) && !M.Keeps(Empty));
        W.C.Change(Empty,0);
        CHECK_BANK(M.StoredJ==Isolated && L.Index(Pack)>=0);
        Do(Operation::Switch,Load);
        Frames(12*Hz,true);
        CHECK_BANK(!M.OutputW && !M.StoredJ && !M.Electric && M.InputJ==Input);
        Do(Operation::Remove,Pack);
        Do(Operation::Undo);
        CHECK_BANK(M.CellId==Pack && !M.StoredJ);
        // Actual recharge after exhaustion and undo. Opening the load
        // first is intentional. No energy enters via the edit.
        Do(Operation::Switch,Load);
        Frames(Hz);
        Do(Operation::Switch,Charge);
        Frames(Hz);
        CHECK_BANK(M.InputJ==Input && M.StoredJ==0.);
        Do(Operation::Crank);
        Frames(10*Hz);
        CHECK_BANK(M.InputJ>Input && M.StoredJ>0. && *Sample().BatteryA>0.);
        Do(Operation::Switch,Charge);
        Frames(Hz);
        Do(Operation::Crank);
        Frames(2*Hz);
        const double Recharged=M.StoredJ;
        CHECK_BANK(Recharged>0. && M.CellId==Pack && !M.Electric);
        // Removing the input mechanism compacts the slots. Only the
        // physical ID travels, never a previous value of its charge.
        Do(Operation::Remove,Gen);
        Do(Operation::Remove,L.Parts[2].Id);
        CHECK_BANK(N.Valid && N.Root<0 && M.CellId==Pack && *Sample().StoredJ==Recharged);
        CHECK_BANK(W.Act(G,Seen,Operation::Crank).Status==Result::Rejected);
        Do(Operation::Switch,Load);
        Frames(Hz);
        CHECK_BANK(M.OutputW>10. && M.StoredJ<Recharged && !M.Turning);
    }
    return Saved;
}

static void Limits()
{
    // Synthetic boundary inputs only. The player route above never seeds
    // either energy or charge. Give the fixture matching prior input work.
    auto Machine=std::make_unique<Workbench>();
    auto& C=Machine->C;
    auto& M=C.Power;
    const Grant G{41,301,Access::Edit};
    Layout L;
    CHECK_BANK(Workbench::Starter(L));
    const Id Gen=L.Parts[7].Id;
    const Id Pack=L.Next;
    auto P=Make(Kind::Battery);
    P.Pos={33.,65.,142.};
    CHECK_BANK(L.Put(P) && L.Connect({0,Gen,Pack,0,0}) && L.Connect({0,Pack,Gen,1,1}));
    C.Change(L,0);
    CHECK_BANK(C.Network.Valid && M.CellId==Pack);
    M.InputJ=M.StoredJ=Copper::PackDC::CapacityJ-.001;
    C.Turn();
    for (int I=0;I<60;++I) CHECK_BANK(M.Advance(C.Built,C.Network,.2));
    CHECK_BANK(!M.Trip && M.StoredJ==Copper::PackDC::CapacityJ && std::abs(M.Balance(C.Network))<1.e-7);
    const auto AtLimit=Observe(G,C,Machine->Blade).Inspect(Pack).Measures;
    CHECK_BANK(AtLimit.BatteryA && *AtLimit.BatteryA==0.);
    C.Halt();
    const double Full=M.StoredJ;
    auto Fault=L;
    CHECK_BANK(Fault.Connect({0,Pack,Pack,0,1}));
    C.Change(Fault,0);
    CHECK_BANK(C.Network.Valid && M.Advance(C.Built,C.Network,1./60.));
    CHECK_BANK(M.Overcurrent && M.Trip && !M.Electric && M.StoredJ==Full && !M.OutputW);
    C.History(false);
    CHECK_BANK(!M.Trip && !M.Overcurrent && M.StoredJ==Full && C.Built.Wires==2);
    for (double Bad:{-1.,Full+1.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
    {
        M.StoredJ=Bad;
        CHECK_BANK(Observe(G,C,Machine->Blade).Read.Status==Result::Rejected);
    }
    M.StoredJ=Full;
    M.CellId=Gen;
    CHECK_BANK(Observe(G,C,Machine->Blade).Read.Status==Result::Rejected);
}

int main()
{
    const double Reference=Cycle(120,0);
    for (int Hz:{24,30,60,90}) CHECK_BANK(std::abs(Cycle(Hz,0)-Reference)<1.e-6);
    Cycle(60,0,true);
    Cycle(60,1); Cycle(60,-1);
    Limits();
    return 0;
}
