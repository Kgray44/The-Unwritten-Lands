// Portable workbench integration. No arguments runs in memory.
// Optionally run "write NEW_DIRECTORY" then "read SAME_DIRECTORY" in a fresh process.
#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

using namespace Ingenuity;

namespace
{
constexpr Identity World{1,2,3,4}, Device{5,6,7,8};
constexpr double Dt=Machine::Step;
double PeakJ=0., PeakKg=0.;

void Check(bool Pass, int Line, const char* Expression)
{
    if (!Pass)
    {
        std::fprintf(stderr,"FAIL Controls.cpp:%d %s\n",Line,Expression);
        std::exit(1);
    }
}
#define CHECK(X) Check(static_cast<bool>(X),__LINE__,#X)

bool Near(double A, double B) { return std::abs(A-B)<1.e-9; }

void Audit(const Machine& M)
{
    CHECK(M.Valid());
    PeakJ=std::max(PeakJ,std::abs(M.ResidualJ()));
    PeakKg=std::max(PeakKg,1000.*std::abs(M.Tanks.UpperM3+M.Tanks.LowerM3-1.));
    CHECK(PeakJ<1.e-7 && PeakKg<1.e-8);
}

Payload Save(const Machine& M)
{
    Payload P;
    CHECK(Encode(M,World,Device,P));
    return P;
}

Machine Restore(const Payload& P)
{
    Machine M;
    CHECK(DecodeBytes(P,World,Device,M));
    CHECK(!M.Meter.Electric.Valid && !M.Meter.Water.Valid && !M.Meter.Board.Connected);
    CHECK(Save(M)==P);
    return M;
}

void Press(Machine& M, Action A, int Count=1)
{
    for (int I=0; I<Count; ++I)
    {
        CHECK(M.Command(A));
        CHECK(!M.Meter.Electric.Valid && !M.Meter.Board.Connected);
        Audit(M);
    }
}

void Blocked(Machine& M, Action A)
{
    const auto Before=Save(M);
    CHECK(!M.Command(A) && Save(M)==Before);
}

void Tick(Machine& M, int Steps=1)
{
    for (int I=0; I<Steps; ++I)
    {
        const double Start=M.Angle, Stored=M.Cell.StoredJ, Light=M.LightJ, Lost=M.LostJ;
        CHECK(!M.Quiet() && M.Advance(Dt));
        Audit(M);
        const auto& R=M.Meter;
        const auto& E=R.Electric;
        const auto& B=R.Board;
        const double Turn=M.Angle-Start;
        CHECK(Turn>=0. && M.LostJ>=Lost-1.e-9);
        CHECK(R.Water.Valid && Near(R.Water.ShaftJ/Dt,9806.65*R.Water.FlowM3s*R.Water.NetHeadM*.70));
        CHECK(Near(R.ShaftW*Dt,R.DriveNm*Turn));
        CHECK(R.ShaftW>=0. && R.ShaftW<=R.Water.ShaftJ/Dt+R.WindW+1.e-9);
        if (M.Mode==Lift) continue;
        CHECK(E.Valid && Near(E.InputJ,M.Unloaded ? 0. : 19.*Turn));
        CHECK(Near(E.GeneratedJ,std::min(.85*E.InputJ,150.*Dt)));
        CHECK(Near(M.Cell.StoredJ-Stored,E.BatteryDeltaJ) && Near(M.LightJ-Light,E.LampJ));
        CHECK(Near(E.InputJ,E.LampJ+E.MotorJ+E.HeatJ+E.BatteryDeltaJ));
        CHECK(B.Connected==M.Wired() && E.Tripped==(M.Circuit==Wiring::Fault));
        CHECK(Near(E.CurrentA*E.VoltageV*Dt,E.LoadJ));
        if (!M.Wired()) continue;
        CHECK(Near(E.LampJ,B.A.LampJ+B.B.LampJ));
        CHECK(Near(E.WireHeatJ,.2*E.CurrentA*E.CurrentA*Dt));
        CHECK(B.SourceV<=24.+1.e-9 && Near(B.SourceV,E.VoltageV+.2*E.CurrentA));
        CHECK(Near(B.SourceV*E.CurrentA*Dt,E.LampJ+E.WireHeatJ));
        for (const auto& Lamp : {B.A,B.B})
        {
            CHECK(Near(Lamp.VoltageV,14.4*Lamp.CurrentA));
            CHECK(Near(Lamp.LampJ,Lamp.VoltageV*Lamp.CurrentA*Dt));
        }
        if (M.Circuit==Wiring::Parallel)
            CHECK(Near(E.CurrentA,B.A.CurrentA+B.B.CurrentA) && Near(B.A.VoltageV,B.B.VoltageV));
        else
            CHECK(Near(E.VoltageV,B.A.VoltageV+B.B.VoltageV) && Near(E.CurrentA,B.A.CurrentA));
    }
}

Machine Partial()
{
    Machine M;
    Press(M,Action::Snap,4);
    Press(M,Action::Circuit,3);
    Press(M,Action::FloatStop);
    Press(M,Action::Open,4);
    Tick(M,8);
    CHECK(M.Advance(.5*Dt) && M.Debt==.5*Dt);
    const auto& B=M.Meter.Board;
    CHECK(M.Circuit==Wiring::Parallel && M.Cell.StoredJ==0. && M.Speed>0.);
    CHECK(B.SourceV>0. && B.SourceV<24. && B.A.LampJ>0. && B.B.LampJ>0.);
    CHECK(Save(M)[4]==3 && Save(M)[43]==19);
    return M;
}

// One authority. Different presentation rates, plus an unseen authority with
// a second queued and no readers. Let quiet time settle all accumulator bits.
void Continue(const Payload& P)
{
    for (int Readers=0; Readers<=2; ++Readers)
    {
        auto Control=Partial();
        CHECK(Save(Control)==P);
        CHECK(Control.Advance(.5*Dt));
        auto M=Restore(P);
        CHECK(M.FloatStop && M.Gate==4 && M.Wired() && M.Debt==.5*Dt);
        CHECK(M.Advance(.5*Dt) && M.Debt==0.);
        const auto& B=M.Meter.Board;
        CHECK(B.SourceV>0. && B.SourceV<24. && B.A.LampJ>0. && B.B.LampJ>0.);
        CHECK(Save(M)==Save(Control) && B.A.LampJ==Control.Meter.Board.A.LampJ &&
              B.B.LampJ==Control.Meter.Board.B.LampJ);
        if (Readers==0)
            std::printf("Resumed two lamps %.6f + %.6f W, supply %.6f V, shaft %.6f W\n",
                        B.A.LampJ/Dt,B.B.LampJ/Dt,B.SourceV,M.Meter.ShaftW);
        const int Hz=Readers==0 ? 1 : Readers==1 ? 120 : 30;
        for (int Frame=0; Frame<30*Hz; ++Frame)
        {
            CHECK(M.Advance(1./Hz));
            if (!Readers && Frame==0)
            {
                CHECK(M.Debt>=Dt);
                Blocked(M,Action::Circuit);
                Blocked(M,Action::Clutch);
                Blocked(M,Action::FloatStop);
            }
            while (M.Debt>=Dt) CHECK(M.Advance(0.));
            Audit(M);
            for (int View=0; View<Readers; ++View)
            {
                const auto Observation=Save(M);
                CHECK(Observation[43]==19);
                CHECK(Near(B.A.LampJ,B.B.LampJ));
            }
            if ((Frame+1)%Hz==0)
            {
                for (int I=0; I<60; ++I) CHECK(Control.Advance(Dt));
                // Accumulator roundoff alone is allowed at each whole second.
                CHECK(M.Debt<1.e-12 && Control.Debt==0.);
                auto Whole=M;
                Whole.Debt=0.;
                CHECK(Save(Whole)==Save(Control));
                if (Frame+1==12*Hz) CHECK(M.LowWater() && !M.Gate && M.Cell.StoredJ>0. && B.B.LampJ>0.);
            }
        }
        CHECK(M.Quiet() && M.LowWater() && M.LightJ>0. && M.Cell.StoredJ==0.);
        CHECK(Save(M)==Save(Control));
    }
}

void Switches()
{
    Machine M;
    Press(M,Action::Snap,2);
    for (auto A : {Action::Clutch,Action::FloatStop,Action::Circuit}) Blocked(M,A);
    Press(M,Action::Snap);
    Blocked(M,Action::Circuit);
    Press(M,Action::Snap);
    Press(M,Action::Open,4);
    Tick(M,12);
    const double Kinetic=M.KineticJ(), Heat=M.LostJ, Rise=M.Height;
    CHECK(Rise>0. && Kinetic>0.);
    Press(M,Action::Clutch);
    CHECK(M.Unloaded && M.Speed==0. && Near(M.LostJ-Heat,Kinetic));
    Tick(M,60);
    CHECK(M.Speed>0. && M.Height==Rise && M.Meter.LiftW==0.);
    Press(M,Action::Circuit);
    CHECK(M.Mode==Charge && M.Speed==0.);
    Tick(M,60);
    CHECK(M.Meter.ShaftW>0. && M.Meter.Electric.InputJ==0. && M.LightJ==0.);
    Press(M,Action::Clutch);
    Tick(M,120);
    CHECK(M.Cell.StoredJ>0. && Near(M.Meter.Board.SourceV,24.));
    const double Single=M.Meter.Board.A.LampJ/Dt;
    CHECK(Single>38. && Single<40. && M.Meter.Board.B.LampJ==0.);
    const double Speed=M.Speed;
    Press(M,Action::Circuit);
    CHECK(M.Speed==Speed && M.Circuit==Wiring::Series);
    Tick(M);
    const double Series=M.Meter.Board.A.LampJ/Dt;
    CHECK(Series>9. && Series<10. && Near(Series,M.Meter.Board.B.LampJ/Dt));
    Press(M,Action::Circuit);
    Tick(M);
    const double Parallel=M.Meter.Board.A.LampJ/Dt;
    CHECK(Parallel>37. && Parallel<38. && Near(Parallel,M.Meter.Board.B.LampJ/Dt));
    Press(M,Action::Circuit);
    const double Stored=M.Cell.StoredJ, Light=M.LightJ;
    M=Restore(Save(M));
    Tick(M,3);
    CHECK(M.Meter.Electric.Tripped && M.Meter.Electric.CurrentA==0. && M.LightJ==Light);
    CHECK(M.Cell.StoredJ>Stored && !M.Wired());
    Press(M,Action::Circuit);
    Tick(M);
    CHECK(M.Circuit==Wiring::Off && !M.Meter.Electric.Tripped && M.LightJ==Light);
    Press(M,Action::Circuit,3);
    Press(M,Action::Close,4);
    Press(M,Action::Clutch);
    Press(M,Action::FloatStop);
    CHECK(Save(M)[43]==27);
    M=Restore(Save(M));
    CHECK(M.Unloaded && M.FloatStop && M.Wired() && !M.Quiet());
    Tick(M);
    CHECK(M.Meter.ShaftW==0. && M.Meter.Electric.BatteryDeltaJ<0. && M.Meter.Board.B.LampJ>0.);
    Press(M,Action::Brake);
    CHECK(M.Quiet() && M.Mode==Lift && M.Circuit==Wiring::Off && M.FloatStop && !M.Unloaded);
    Press(M,Action::Clutch);
    Press(M,Action::Remove,2);
    CHECK(!M.Unloaded && !M.FloatStop && Save(M)[4]==2);
    std::printf("Each active lamp, single %.6f W, series %.6f W, parallel %.6f W\n",
                Single,Series,Parallel);
}

void Reject(Payload Bad)
{
    RecordDetail::Put(Bad,RecordDetail::ChecksumAt,RecordDetail::Checksum(Bad));
    Machine Out;
    const auto Before=Save(Out);
    CHECK(!Decode(Bad,World,Device,Out) && Save(Out)==Before);
}

void FloatValve()
{
    Machine M;
    Press(M,Action::Snap,4);
    Press(M,Action::FloatStop);
    Press(M,Action::Select);
    Press(M,Action::Open,4);
    for (int I=0; M.Gate && I<900; ++I) Tick(M);
    CHECK(M.LowWater() && M.Gate==0 && M.Tanks.UpperM3>=Machine::LowM3-.025*Dt);
    CHECK(M.Cell.StoredJ>0. && M.Meter.Water.FlowM3s>0.);
    auto Invalid=Save(M);
    Invalid[39]=1;
    Reject(Invalid);
    M=Restore(Save(M));
    Blocked(M,Action::Open);
    const double AtStop=M.Tanks.UpperM3;
    Tick(M);
    CHECK(M.Tanks.UpperM3==AtStop && M.Meter.Water.FlowM3s==0.);
    Press(M,Action::FloatStop);
    Press(M,Action::Open);
    Press(M,Action::FloatStop);
    CHECK(M.Gate==0 && M.LowWater());
    Press(M,Action::Select,2);
    CHECK(M.Mode==ReturnPump);
    Tick(M,30);
    CHECK(M.Meter.Return.FlowM3s<0. && !M.LowWater() && M.Gate==0);
    Press(M,Action::Open);
}

void Records(const Payload& P)
{
    // Frozen 136-byte v2 fixture. CRC independently computed with zlib.crc32.
    Payload Legacy{'I','G','E','N',2,1,1,0,0,0,2,0,0,0,3,0,0,0,4,0,0,0,
                   5,0,0,0,6,0,0,0,7,0,0,0,8,0,0,0,4,4,6,0,1,0,
                   0xcd,0xcc,0xcc,0xcc,0xcc,0xcc,0xec,0x3f,0x9a,0x99,0x99,0x99,0x99,0x99,0xb9,0x3f};
    Legacy[132]=0x1c; Legacy[133]=0x72; Legacy[134]=0xf3; Legacy[135]=0xec;
    Machine M;
    Press(M,Action::Snap,4);
    Press(M,Action::Shift);
    Press(M,Action::WindClutch);
    Press(M,Action::Open,4);
    CHECK(Save(M)==Legacy);
    auto Old=Restore(Legacy);
    CHECK(!Old.Unloaded && !Old.FloatStop && Old.Circuit==Wiring::Off);
    Press(Old,Action::FloatStop,2);
    CHECK(Save(Old)==Legacy);

    for (std::size_t Bit=0; Bit<P.size()*8; ++Bit)
    {
        auto Bad=P;
        Bad[Bit/8]^=static_cast<std::uint8_t>(1u<<(Bit%8));
        CHECK(!Decode(Bad,World,Device,M));
    }
    CHECK(!Decode(P,Device,World,M) && Save(M)==Legacy);
    // Examine every flag byte with both versions and fresh checksums.
    for (int Version : {2,3})
        for (int Flag=0; Flag<256; ++Flag)
        {
            auto Test=P;
            Test[4]=static_cast<std::uint8_t>(Version);
            Test[43]=static_cast<std::uint8_t>(Flag);
            const bool Legal=Version==2 ? Flag==0 : Flag>0 && Flag<32 && (Flag&7)<=4;
            if (!Legal) { Reject(Test); continue; }
            RecordDetail::Put(Test,RecordDetail::ChecksumAt,RecordDetail::Checksum(Test));
            const auto Loaded=Restore(Test);
            CHECK(int(Loaded.Circuit)==(Flag&7));
            CHECK(Loaded.Unloaded==bool(Flag&8) && Loaded.FloatStop==bool(Flag&16));
        }
    auto Bad=P;
    Bad[41]=Lamp;
    Reject(Bad);
    for (auto Flag : {8,16})
    {
        Bad=Legacy;
        Bad[4]=3; Bad[38]=2; Bad[39]=0; Bad[42]=0; Bad[43]=static_cast<std::uint8_t>(Flag);
        Reject(Bad);
    }
    Bad=P;
    RecordDetail::Put(Bad,60,std::bit_cast<std::uint64_t>(100.));
    Reject(Bad);
    Bad=P;
    RecordDetail::Put(Bad,116,std::bit_cast<std::uint64_t>(std::numeric_limits<double>::quiet_NaN()));
    Reject(Bad);
}
}

int main(int Count, char** Args)
{
    if (Count==1)
    {
        const auto P=Save(Partial());
        Switches();
        FloatValve();
        Records(P);
        Continue(P);
        std::printf("PASS controls, v2 bytes, v3 settings, 0/1/2 readers, peak %.4g J, %.4g kg\n",
                    PeakJ,PeakKg);
        return 0;
    }
    if (Count!=3) return 2;
    const std::filesystem::path Directory(Args[2]);
    const auto Path=Directory/"parallel.bin";
    const std::string_view Phase(Args[1]);
    if (Phase=="write")
    {
        const auto M=Partial();
        const auto P=Save(M);
        CHECK(std::filesystem::create_directory(Directory));
        std::ofstream File(Path,std::ios::binary);
        File.write(reinterpret_cast<const char*>(P.data()),P.size());
        File.close();
        CHECK(File);
        std::printf("Saved %zu bytes, two lamps at %.6f W each, %.6f s pending\n",
                    P.size(),M.Meter.Board.A.LampJ/Dt,M.Debt);
        return 0;
    }
    if (Phase!="read") return 2;
    Payload P;
    std::ifstream File(Path,std::ios::binary);
    CHECK(File.read(reinterpret_cast<char*>(P.data()),P.size()));
    CHECK(File.peek()==std::char_traits<char>::eof() && !File.bad());
    Continue(P);
    std::puts("PASS restart with two lit lamps through low water and cell depletion");
}
