// Replay the controller's K frame outside Unreal. Read-only, no game APIs.
// With no input run just the replay checks from a synthetic starting point.
#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace Ingenuity;

static void Require(bool Test)
{
    if (!Test) { std::fputs("Replay failed\n",stderr); std::exit(1); }
}

static void Replay(const char* Path,bool Dynamic)
{
    constexpr Identity World{0x49474501,1,1,1},Bed{0x42454e43,1,1,1};
    Machine M;
    auto ActionKey=[&](Action Key){Require(M.Command(Key));};
    auto Run=[&](int Count)
    {
        for (int I=0;I<Count;++I)
        {
            Require(M.Advance(static_cast<float>(Machine::Step)) && M.Valid() && std::abs(M.ResidualJ())<1.e-7);
            const auto& Pump=M.Meter.Motor;
            if (Pump.Valid)
            {
                const double TerminalJ=Pump.VoltageV*Pump.CurrentA*Pump.RunS;
                Require(std::abs(TerminalJ-Pump.InputJ)<1.e-8 &&
                    std::abs(TerminalJ-Pump.MotorHeatJ-Pump.Water.PumpJ-Pump.KineticDeltaJ)<1.e-8);
            }
        }
    };
    Payload Record;
    if (Path)
    {
        std::ifstream File(Path,std::ios::binary);
        Require(bool(File.read(reinterpret_cast<char*>(Record.data()),Record.size())));
        Require(File.peek()==std::char_traits<char>::eof() && !File.bad());
        Require(Record[4]==3 || Record[4]==5);
        Dynamic=Record[4]==5;
    }
    else
    {
        std::puts(Dynamic ? "Synthetic self-test only, v5" : "Synthetic self-test only, v3");
        M.Motion.Enabled=Dynamic;
        for (int I=0;I<4;++I) ActionKey(Action::Snap);
        for (int I=0;I<4;++I) ActionKey(Action::Open);
        ActionKey(Action::Select);
        Run(120);
        ActionKey(Action::Circuit);
        ActionKey(Action::FloatStop);
        Run(125);
        ActionKey(Action::Circuit);
        Run(70);
        ActionKey(Action::Circuit);
        Run(51);
        Require(Encode(M,World,Bed,Record) && Record[4]==(Dynamic ? 5 : 3));
    }
    auto Restore=[&]()
    {
        Require(Decode(Record,World,Bed,M) && M.Parts==4 && M.Gate==4 && M.Mode==Charge &&
                M.Circuit==Wiring::Parallel && M.FloatStop && !M.Unloaded && M.Speed>0. &&
                M.Cell.StoredJ>0. && !M.Meter.Electric.Valid && M.Motion.Enabled==Dynamic &&
                !M.Settling() && M.Aperture()==1.);
        Payload Copy;
        Require(Encode(M,World,Bed,Copy) && Copy==Record);
    };
    auto Emit=[&](const char* Name)
    {
        std::printf("%s,%d,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f,%.10f\n",Name,M.Gate,
            M.Tanks.UpperM3*1000.,M.Speed,M.Cell.StoredJ,M.LightJ,M.Meter.Return.FlowM3s*1000.,
            M.Meter.Alternating.Hz,M.Meter.Motor.SpeedRadS);
    };
    Restore();
    Emit("Parallel");
    Run(9);
    ActionKey(Action::Circuit);
    Run(51);
    Require(M.Meter.Electric.Tripped && !M.LampW(0));
    Emit("Trip");
    Restore();
    ActionKey(Action::Clutch);
    Run(51);
    Require(M.Speed>0. && M.Meter.Electric.GeneratedJ==0. && M.LampW(1)>0.);
    Emit("Free");
    Run(9);
    ActionKey(Action::Clutch);
    Run(171);
    Emit("Running");
    Run(140);
    Require(!M.Gate && M.LowWater());
    Emit("Float");
    Restore();
    ActionKey(Action::FloatStop);
    for (const char* Name:{"AC","Wye","Delta"})
    {
        ActionKey(Action::Alternator);
        Run(M.Mode==SinglePhase ? 175 : 71);
        Require(M.Meter.Alternating.Energized && !M.Meter.Electric.Valid);
        Emit(Name);
        Run(9);
    }
    for (int I=0;I<4;++I) ActionKey(Action::Close);
    ActionKey(Action::PumpDrive);
    Run(81);
    Require(!M.Speed && M.Meter.Return.FlowM3s<0. && M.Meter.Motor.Valid &&
            (Dynamic ? M.Motion.Pump.Energy()>0. : M.Meter.Motor.KineticDeltaJ==0.));
    Emit("Impeller");
}

int main(int Argc,char** Argv)
{
    Require(Argc==1 || Argc==2);
    if (Argc==2) Replay(Argv[1],false);
    else
    {
        Replay(nullptr,false);
        Replay(nullptr,true);
    }
}
