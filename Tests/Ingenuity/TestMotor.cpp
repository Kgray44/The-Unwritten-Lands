#include "WorkshopDrive.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <limits>
using namespace Ingenuity::Forge;
using namespace Ingenuity::Forge::Spatial;
#define REQUIRE_MOTOR(X) do {if (!(X)) {std::fprintf(stderr,"Motor %d: %s\n",__LINE__,#X);std::exit(1);}}while(false)

struct RunResult {double Hand,Shaft,Current,Volts,Load,Heat;};
static RunResult Run(bool Brake,int Reverse,int Hz)
{
    auto Ptr=std::make_unique<Workbench>();
    auto& W=*Ptr;
    const Grant G{41,301,Access::Edit};
    W.Refresh(G);
    const auto& Seen=W.View.Seen;
    auto Do=[&](Operation Op,Id Which=0)
    {
        const auto R=W.Act(G,Seen,Op,Which);
        if (R.Status!=Result::Committed) std::fprintf(stderr,"%s (%s)\n",R.Detail,W.C.Network.Why);
        REQUIRE_MOTOR(R.Status==Result::Committed);
    };
    auto Install=[&](Request Q)
    {
        const auto P=W.Preview(G,Seen,Q);
        if (P.State.Status!=Result::Preview)
            std::fprintf(stderr,"part %d, wire %d: %s\n",W.C.Built.Count,W.C.Built.Wires,P.State.Detail);
        REQUIRE_MOTOR(P.State.Status==Result::Preview && W.Submit(G,P.Key).Status==Result::Committed);
        REQUIRE_MOTOR(W.Submit(G,P.Key).Status==Result::Rejected);
        return P.Item;
    };
    Do(Operation::Starter);
    const auto Gen=W.C.Built.Parts[7].Id;
    auto Plate=Make(Kind::Switch);
    Plate.Pos={33.,65.,190.};
    const auto S=Install(Placement{Plate});
    auto Fit=[&](Kind K,double X)
    {
        auto P=Make(K);
        P.Pos={X,130.,142.};
        return Install(Placement{P});
    };
    Fit(Kind::Bearing,35.);
    const auto Axle=Fit(Kind::Shaft,0.);
    const auto Motor=Fit(Kind::Motor,-27.);
    const auto Wheel=Fit(Kind::Flywheel,17.);
    if (Brake) Fit(Kind::Brake,0.);
    const auto& L=W.C.Built;
    const auto& N=W.C.Network;
    const auto& M=W.C.Power;
    const auto& MotorPart=L.Parts[L.Index(Motor)];
    REQUIRE_MOTOR(Geometry(L,MotorPart).Count==3);
    const Vec Eye{-590.,0.,163.};
    for (int Pin=0;Pin<2;++Pin)
    {
        const auto Hit=Nearest(L,Eye,MotorPart.Post(Pin)-Eye);
        REQUIRE_MOTOR(Hit.Item==Motor && Hit.Pin==Pin);
    }
    // An isolated motor lead must not unplug the generator's own light.
    if (!Reverse && !Brake && Hz==120)
    {
        const int GSlot=L.Index(Gen);
        Train Pilot;
        REQUIRE_MOTOR(Pilot.Build(L) && Pilot.Generator>0. && !Pilot.Plugged[GSlot]);
        Install(Wire{0,S,Motor,1,0});
        REQUIRE_MOTOR(N.Valid && !N.Plugged[GSlot] && N.Generator==Pilot.Generator);
        REQUIRE_MOTOR(N.Resistance==Pilot.Resistance && N.LoadsNm[GSlot]==Pilot.LoadsNm[GSlot]);
        Motion Isolated,Reference;
        Isolated.Turning=Reference.Turning=true;
        auto A=L,B=L;
        for (int I=0;I<240;++I)
        {
            Isolated.Step(A,N,1./120.);
            Reference.Step(B,Pilot,1./120.);
        }
        REQUIRE_MOTOR(!Isolated.Trip && !Isolated.RotorRadS && Isolated.OutputW>0.);
        REQUIRE_MOTOR(std::abs(Isolated.OutputW-Reference.OutputW)<1.e-8);
        REQUIRE_MOTOR(std::abs(Isolated.Omega-Reference.Omega)<1.e-8);
        REQUIRE_MOTOR(!N.Motor.Voltage(2*GSlot,2*GSlot+1,Isolated.Omega,0.));
        REQUIRE_MOTOR(std::abs(Isolated.LightWatts(N,GSlot)-Reference.OutputW)<1.e-8);
        Do(Operation::Undo);
        REQUIRE_MOTOR(L.Wires==0);
    }
    Install(Wire{0,Gen,S,0,0});
    Install(Wire{0,S,Motor,1,Reverse});
    const auto Return=Install(Wire{0,Motor,Gen,1-Reverse,1});
    REQUIRE_MOTOR(N.Valid && N.OutputJ>0. && N.Output[L.Index(Axle)] && N.Output[L.Index(Wheel)]);
    auto Advance=[&](int Frames)
    {
        for (int I=0;I<Frames;++I)
        {
            const double Heat=M.HeatJ;
            W.Advance(G,1./Hz);
            REQUIRE_MOTOR(!M.Trip && M.HeatJ>=Heat-1.e-8 && std::abs(M.Balance(N))<1.e-7);
        }
    };
    Do(Operation::Crank);
    Advance(Hz*3);
    REQUIRE_MOTOR(M.RotorRadS==0. && M.Omega>0.);
    Do(Operation::Switch,S);
    Advance(1);
    REQUIRE_MOTOR(M.RotorRadS==0. && W.Blade.Pending);
    Advance(Hz-1);
    const double Startup=std::abs(M.RotorRadS);
    REQUIRE_MOTOR(Startup>0. && !W.Blade.Pending);
    Advance(Hz*24);
    const auto Read=W.View.Inspect(Motor).Measures;
    REQUIRE_MOTOR(Read.MotorV && Read.MotorA && Read.MotorNm && Read.RadPerSec && Read.Rpm);
    const auto Lead=MeasureLead(G,W.C,W.Blade,Seen,Return);
    REQUIRE_MOTOR(Lead.Amps && std::abs(*Lead.Amps-std::abs(*Read.MotorA))<1.e-8);
    REQUIRE_MOTOR(std::abs(*Read.MotorV-MotorCircuit::K*M.RotorRadS-MotorCircuit::Ohms*(*Read.MotorA))<1.e-8);
    REQUIRE_MOTOR(*Read.MotorNm*M.RotorRadS>0. && (Reverse ? M.RotorRadS<0. : M.RotorRadS>0.));
    REQUIRE_MOTOR(W.View.Inspect(Axle).Measures.Rpm==Read.Rpm && W.View.Inspect(Wheel).Measures.Rpm==Read.Rpm);
    REQUIRE_MOTOR(M.WindingJ>0. && M.HeatJ>=M.WindingJ+M.LoadJ-1.e-7);
    REQUIRE_MOTOR(!Brake ? Startup<std::abs(M.RotorRadS) : M.LoadJ>0.);
    RunResult Out{M.Omega,M.RotorRadS,*Read.MotorA,*Read.MotorV,M.LoadJ,M.WindingJ};
    std::printf("motor Hz=%d brake=%d reversed=%d crank=%.7f shaft=%.7f V=%.6f A=%.6f brakeJ=%.6f windingJ=%.6f balanceJ=%.3g\n",
        Hz,int(Brake),Reverse,Out.Hand,Out.Shaft,Out.Volts,Out.Current,Out.Load,Out.Heat,M.Balance(N));
    Do(Operation::Switch,S);
    Advance(Hz/2);
    REQUIRE_MOTOR(!L.Parts[L.Index(S)].Closed && std::abs(M.RotorRadS)>0. &&
        std::abs(M.RotorRadS)<std::abs(Out.Shaft) && std::abs(N.Motor.MotorA(M.Omega,M.RotorRadS))<1.e-8);
    Do(Operation::Crank);
    // C stops the crank, not the independently supported flywheel.
    // With open contacts integrate J dw/dt = -D - B w to the dry stop.
    const double Time=N.OutputJ/N.OutputResistance*
        std::log1p(N.OutputResistance*std::abs(M.RotorRadS)/N.OutputDrag);
    const double Before=M.InputJ;
    const int Limit=int(std::ceil(Time*Hz))+2;
    int Frames=0;
    while (M.Turning && Frames<Limit) {Advance(1);++Frames;}
    std::printf("open coast observed=%.6f predicted=%.6f J=%.9f\n",double(Frames)/Hz,Time,N.OutputJ);
    REQUIRE_MOTOR(std::abs(double(Frames)/Hz-Time)<2./Hz && M.InputJ==Before);
    REQUIRE_MOTOR(!M.Turning && !M.Omega && !M.RotorRadS);
    Do(Operation::Remove,Motor);
    REQUIRE_MOTOR(L.Wires==1 && N.Motor.Rotor<0);
    Do(Operation::Undo);
    REQUIRE_MOTOR(L.Wires==3 && N.Motor.Rotor==L.Index(Motor) && M.Kinetic(N)==0.);
    return Out;
}

int main()
{
    using namespace Copper;
    NetworkDC Net;
    const Branch E[]={{0,1,.5},{0,1,8.},{2,3,12.},{2,3,12.}};
    REQUIRE_MOTOR(Net.Build(5,E));
    NetworkDC::Sources Source{};
    NetworkDC::Sample Sample;
    for (const double V:{6.,12.,-12.})
    {
        Source[0]=V;
        REQUIRE_MOTOR(Net.Solve(Source,Sample));
        REQUIRE_MOTOR(std::abs(Sample.A[1]-V/8.5)<1.e-9 && std::abs(Sample.HeatW-Sample.SupplyW)<1.e-9);
        REQUIRE_MOTOR(!Net.Probe(Sample,0,2) && Net.Probe(Sample,2,3)==0.);
    }
    Source[0]=std::numeric_limits<double>::quiet_NaN();
    REQUIRE_MOTOR(!Net.Solve(Source,Sample));
    const Branch Bad[]={{0,1,0.}};
    REQUIRE_MOTOR(!Net.Build(2,Bad));
    const auto Free=Run(false,0,120),Loaded=Run(true,0,120),Reverse=Run(false,1,120);
    REQUIRE_MOTOR(Loaded.Hand<Free.Hand && Loaded.Current>Free.Current && Loaded.Shaft<Free.Shaft);
    REQUIRE_MOTOR(Reverse.Shaft<0. && Reverse.Current<0.);
    for (int Hz:{30,60})
    {
        const auto Repeat=Run(false,0,Hz);
        REQUIRE_MOTOR(std::abs(Free.Shaft-Repeat.Shaft)<1.e-7 && std::abs(Free.Hand-Repeat.Hand)<1.e-7);
    }
}
