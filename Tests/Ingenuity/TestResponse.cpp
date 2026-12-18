#include "Record.h"
#include <cassert>
#include <cstdio>
using namespace Ingenuity;
int main()
{
    Machine M; M.Motion.Enabled=true;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto Key=[&](Action A){
        if (!M.Command(A)) {std::printf("Rejected action %d, gate %d, parts %d, mode %d, debt %.12g\n",
            int(A),M.Gate,M.Parts,M.Mode,M.Debt);assert(false);}
        assert(M.Valid());
    };
    auto Run=[&](int Steps)
    {
        for (int N=0;N<Steps;++N)
        {
            const double Loss=M.LostJ;
            assert(M.Advance(M.Step));
            assert(M.Valid() && M.LostJ>=Loss-1.e-8);
            const auto& P=M.Meter.Motor;
            if (P.Valid)
            {
                assert(std::abs(P.InputJ-P.MotorHeatJ-P.Water.LossJ-
                    P.Water.DeltaPotentialJ-P.KineticDeltaJ)<1.e-8);
                assert(P.MotorHeatJ>=-1.e-8);
                assert(std::abs(P.InputJ-P.VoltageV*P.CurrentA*P.RunS)<1.e-8);
            }
        }
    };
    for (int I=0;I<4;++I) Key(Action::Snap);
    const auto Reset=M;
    for (int I=0;I<4;++I) Key(Action::Open);
    assert(M.Aperture()==0. && !M.Quiet());
    Run(1);
    assert(M.Aperture()>0. && M.Aperture()<.1 && M.Motion.Flow.At(.78)==0.);
    Run(134);
    std::printf("lift %.6f m, %.4f rad/s\n",M.Height,M.Speed);
    assert(M.Motion.Flow.At(.78)>0. && M.Height>.2);
    Run(236);
    assert(M.Height==M.Top && M.Speed==0.);
    Key(Action::Select); Run(185);
    const double Charged=M.Cell.StoredJ;
    for (int I=0;I<4;++I) Key(Action::Close);
    Key(Action::Select); Run(70);
    std::printf("charge %.4f, lamp %.4f J, light %.4f J\n",Charged,M.Cell.StoredJ,M.LightJ);
    assert(M.LightJ>10. && M.Motion.Filament[0].At>0.);
    Key(Action::Select); Run(1);
    const double Start=M.Motion.Pump.Speed;
    assert(Start>0. && Start<25. && M.Meter.Motor.ValveClosed && M.Motion.Flow.RiserCm==0.);
    int On=1;
    while (On<39 && !M.Motion.Flow.RiserCm) {Run(1);++On;}
    std::printf("pump start %.4f rad/s, discharge step %d, front %.4f cm\n",Start,On,M.Motion.Flow.RiserCm);
    assert(On>2 && On<39 && M.Motion.Flow.RiserCm<10.);
    Run(40-On);
    const double Fast=M.Motion.Pump.Speed,Front=M.Motion.Flow.RiserCm;
    assert(Fast>Start && M.Meter.Return.FlowM3s<0.);
    Key(Action::Select); Run(1);
    assert(M.Motion.Pump.Speed>0. && M.Motion.Pump.Speed<Fast && M.Motion.Flow.RiserCm>Front &&
        M.Meter.Return.FlowM3s<0. && M.Meter.Motor.InputJ==0. && M.Meter.Motor.KineticDeltaJ<0. &&
        M.Motion.Saw.Speed>0. && M.Motion.Saw.Speed<2.);
    Run(55);
    assert(M.Tool.WorkJ()>0. && !M.Motion.Flow.Active());
    Key(Action::Brake);
    assert(!M.Command(Action::Remove));
    Run(35);
    std::printf("coast %.4f rad/s, saw work %.4f J, residual %.12g J\n",M.Motion.Pump.Speed,M.Tool.WorkJ(),M.ResidualJ());
    assert(M.Quiet());
    Key(Action::Remove);

    M=Reset;
    for (int I=0;I<4;++I) Key(Action::Open);
    Key(Action::Select); Run(120);
    Key(Action::Circuit); Key(Action::FloatStop); Run(125);
    Key(Action::Circuit); Run(70);
    Key(Action::Circuit); Run(1);
    Identity W{1},B{2}; Payload Bytes{};
    assert(!Encode(M,W,B,Bytes) && Bytes[4]==0);
    Run(50);
    assert(Encode(M,W,B,Bytes) && Bytes[4]==5);
    Machine Next;
    assert(Decode(Bytes,W,B,Next) && Next.Motion.Enabled && Next.Aperture()==M.Aperture());
    Key(Action::FloatStop); Key(Action::Alternator); Run(344);
    for (int I=0;I<4;++I) Key(Action::Close);
    Key(Action::PumpDrive); Run(81);
    assert(M.Meter.Return.FlowM3s<0. && M.Cell.StoredJ<Next.Cell.StoredJ);
    std::printf("impeller %.4f rad/s, %.6f L/s, %.5f J stored\n",
        M.Motion.Pump.Speed,-1000.*M.Meter.Return.FlowM3s,M.Motion.Pump.Energy());
    Run(3600); assert(M.Quiet() && M.Motion.Energy()==0.);
    M=Reset;
    Key(Action::Open);Run(3);Key(Action::Close);
    const double Previous=M.Aperture();
    Run(1);assert(M.Aperture()>Previous);
    Run(180);assert(M.Quiet());
    M=Reset;
    M.Mode=ReturnPump;
    M.Tanks.UpperM3=1.; M.Tanks.LowerM3=0.;
    M.Cell.StoredJ=10.;
    M.WindJ=PotentialJ(M.Tanks)-PotentialJ(FTanks{})+10.;
    assert(M.Valid() && M.Quiet());
    Run(10);assert(M.Cell.StoredJ==10. && M.Motion.Energy()==0.);
    // Same physical interval at different presentation rates.
    M=Reset; Key(Action::Open); Key(Action::Open);
    auto Slow=M,FastFrames=M;
    for (int N=0;N<60;++N) assert(Slow.Advance(1./30.));
    for (int N=0;N<480;++N) assert(FastFrames.Advance(1./240.));
    assert(Slow.Valid() && FastFrames.Valid() && Slow.Height==FastFrames.Height &&
        Slow.Angle==FastFrames.Angle && Slow.Aperture()==FastFrames.Aperture() &&
        Slow.Motion.Flow.At(.78)==FastFrames.Motion.Flow.At(.78));
    std::puts("PASS gate reversal, travel, rotor, saw, filament, resume, depletion and energy");
}
