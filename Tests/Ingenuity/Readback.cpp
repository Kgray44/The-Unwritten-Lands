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

int main(int Argc,char** Argv)
{
    constexpr Identity World{0x49474501,1,1,1},Bed{0x42454e43,1,1,1};
    Machine M;
    auto ActionKey=[&](Action Key){Require(M.Command(Key));};
    auto Run=[&](int Count)
    {
        for (int I=0;I<Count;++I)
            Require(M.Advance(static_cast<float>(Machine::Step)) && M.Valid() && std::abs(M.ResidualJ())<1.e-7);
    };
    Payload Record;
    Require(Argc==1 || Argc==2);
    if (Argc==2)
    {
        std::ifstream File(Argv[1],std::ios::binary);
        Require(bool(File.read(reinterpret_cast<char*>(Record.data()),Record.size())));
        Require(File.peek()==std::char_traits<char>::eof() && !File.bad());
    }
    else
    {
        std::puts("Synthetic self-test only");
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
        Require(Encode(M,World,Bed,Record));
    }
    auto Restore=[&]()
    {
        Require(Decode(Record,World,Bed,M) && M.Parts==4 && M.Gate==4 && M.Mode==Charge &&
                M.Circuit==Wiring::Parallel && M.FloatStop && !M.Unloaded && M.Speed>0. &&
                M.Cell.StoredJ>0. && !M.Meter.Electric.Valid);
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
    Require(!M.Speed && M.Meter.Return.FlowM3s<0.);
    Emit("Impeller");
}
