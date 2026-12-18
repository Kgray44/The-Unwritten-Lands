#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cassert>
#include <cstdio>

using namespace Ingenuity;
constexpr Identity World{1},Device{2};
static double Worst=0.;
void Tick(Machine& M,int N)
{
    for(int K=0;K<N;++K)
    {
        const double Before=M.Angle;
        const double Up=M.Meter.UpM,Down=M.Meter.DownM;
        assert(M.Advance(M.Step) && M.Valid());
        if (!M.Quiet())
        {
            assert(std::abs(M.Meter.UpM-Up+M.Meter.Return.VelocityMs*M.Step)<1.e-12);
            assert(std::abs(M.Meter.DownM-Down-M.Meter.Water.VelocityMs*M.Step)<1.e-12);
        }
        Worst=std::max(Worst,std::abs(M.ResidualJ()));
        if (M.AC() && M.Meter.Alternating.Energized)
        {
            const auto& A=M.Meter.Alternating;
            assert(!M.Meter.Electric.Valid && M.Meter.Electric.GeneratedJ==0.);
            assert(A.InputJ<=(M.Angle-Before)*19.+1.e-10);
            assert(std::abs(A.Hz-40.*(M.Angle-Before)/(M.Step*2.*std::numbers::pi))<1.e-8);
            assert(std::abs(M.LampW(0)+M.LampW(1)+M.LampW(2)-A.RealW)<1.e-10);
        }
        if (M.Mode==Centrifugal && M.Meter.Motor.RunS>0.)
        {
            const auto& D=M.Meter.Motor;
            assert(D.Water.FlowM3s<=0. && D.VoltageV<=24. && D.CurrentA<=6.);
            assert(std::abs(D.InputJ-D.Water.PumpJ-D.MotorHeatJ)<1.e-8);
            assert(std::abs(D.InputJ-D.VoltageV*D.CurrentA*D.RunS)<1.e-8);
        }
    }
}
Payload Save(const Machine& M)
{
    Payload Data;
    assert(Encode(M,World,Device,Data));
    return Data;
}
void Restart(Machine M)
{
    auto P=Save(M);
    Machine Resumed;
    assert(P[4]==4 && Decode(P,World,Device,Resumed));
    assert(!Resumed.Meter.Alternating.Valid && !Resumed.Meter.Motor.Valid && P==Save(Resumed));
    for (auto Bad : {2,3,5})
    {
        auto Invalid=P;
        Invalid[4]=std::uint8_t(Bad);
        RecordDetail::Put(Invalid,132,RecordDetail::Checksum(Invalid));
        assert(!Decode(Invalid,World,Device,Resumed) && P==Save(Resumed));
    }
    Tick(Resumed,360);
    Tick(M,360);
    assert(Save(M)==Save(Resumed));
}
int main()
{
    Machine M;
    auto Tap=[&](Action A){assert(M.Command(A));};
    assert(!M.Command(Action::Alternator) && !M.Command(Action::PumpDrive));
    for(int I=0;I<4;++I) Tap(Action::Snap);
    for(int I=0;I<4;++I) Tap(Action::Open);
    Tap(Action::Select);
    Tick(M,120);
    Tap(Action::Circuit);
    Tap(Action::FloatStop);
    Tick(M,125);
    Tap(Action::Circuit);
    Tick(M,70);
    Tap(Action::Circuit);
    Tick(M,51);
    const auto Snapshot=Save(M);
    const double Stored=M.Cell.StoredJ;
    assert(Stored>150.);
    Tick(M,9);
    Tap(Action::Circuit);
    Tick(M,60);
    assert(M.Meter.Electric.Tripped && Decode(Snapshot,World,Device,M));
    Tap(Action::Clutch);
    Tick(M,60);
    assert(M.Speed>0. && M.Meter.Electric.GeneratedJ==0.);
    Tap(Action::Clutch);
    Tick(M,171);
    assert(M.Meter.Electric.GeneratedJ>0.);
    Tick(M,140);
    assert(M.LowWater() && !M.Gate && !M.Command(Action::Open));
    std::printf("Float shut at %.6f L, recalled %.6f J\n",1000.*M.Tanks.UpperM3,Stored);
    assert(Decode(Snapshot,World,Device,M));
    Tap(Action::FloatStop);
    for (int I=0;I<3;++I)
    {
        Tap(Action::Alternator);
        Tick(M,I==0 ? 175 : 71);
        const auto& A=M.Meter.Alternating;
        assert(M.Mode==SinglePhase+I && A.Energized && M.Cell.StoredJ==Stored && M.LampW(0)>0.);
        assert((M.LampW(2)>0.)==(I>0));
        std::printf("Bank %d: %.6f Hz, %.6f V RMS, %.6f A, %.6f W total, %.6f W per lamp\n",
                    I,A.Hz,A.LineV,A.LineA,A.RealW,M.LampW(0));
        Restart(M);
        Tick(M,9);
    }
    for(int I=0;I<4;++I) Tap(Action::Close);
    Tap(Action::PumpDrive);
    assert(!M.Command(Action::PumpDrive) && M.Speed==0.);
    const double Initial=M.Tanks.UpperM3;
    Tick(M,81);
    const auto& D=M.Meter.Motor;
    assert(D.Valid && D.SpeedRadS>0. && D.Water.FlowM3s<0. && M.Tanks.UpperM3>Initial);
    std::printf("Pump %.6f V, %.6f A, %.6f Nm, %.6f rad/s, %.6f Pa, %.6f L/s\n",
        D.VoltageV,D.CurrentA,D.TorqueNm,D.SpeedRadS,D.PumpPressurePa,D.Water.FlowM3s*1000.);
    Restart(M);
    Tick(M,600);
    assert(M.Quiet() && M.Cell.StoredJ<1.e-10 && M.LampW(0)==0.);
    Tap(Action::Alternator);
    Tick(M,60);
    assert(M.Quiet() && M.Meter.Alternating.RealW==0.);
    Tap(Action::Select);
    assert(M.Mode==Lift);
    // One sight glass can be rising while the net high tank level falls.
    M=Machine{};
    for(int I=0;I<4;++I) Tap(Action::Snap);
    for(int I=0;I<4;++I) Tap(Action::Open);
    Tap(Action::Select);
    Tick(M,210);
    assert(M.Cell.StoredJ>200.);
    Tap(Action::PumpDrive);
    const auto Start=M.Tanks.UpperM3;
    Tick(M,90);
    assert(M.Meter.UpM>0. && M.Meter.DownM>0. && M.Tanks.UpperM3<Start);
    assert(std::abs(Start-M.Tanks.UpperM3-M.Meter.DownM*WaterDetail::PipeM2+
                    M.Meter.UpM*PumpDriveSpec{}.PipeAreaM2)<1.e-12);
    Tap(Action::Brake);
    assert(!M.Meter.UpM && !M.Meter.DownM);
    Tap(Action::PumpDrive);
    M.Tanks.UpperM3=std::nextafter(1.,0.);
    M.Tanks.LowerM3=1.e-18;
    assert(!M.BatteryLoad() && M.Quiet());
    Tap(Action::Brake);
    M.Tanks.UpperM3=1.e-18;
    M.Tanks.LowerM3=std::nextafter(1.,0.);
    Tap(Action::Open);
    assert(M.Quiet());
    std::printf("PASS exact device continuation and peak %.4g J\n",Worst);
}
