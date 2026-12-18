#include "../../Source/UnwrittenLands/Engineering/Machine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

namespace
{
void Check(bool Ok, int Line)
{
    if (!Ok)
    {
        std::fprintf(stderr, "Machine check failed at line %d\n", Line);
        std::exit(1);
    }
}
#define CHECK(Value) Check((Value), __LINE__)

bool Near(double A, double B, double Tolerance=1.e-9)
{
    return std::abs(A-B)<Tolerance;
}

double PeakEnergyJ=0., PeakVolumeM3=0.;

void Audit(const Machine& M)
{
    CHECK(M.Valid());
    const double Volume=std::abs(M.Tanks.UpperM3+M.Tanks.LowerM3-1.);
    const double Energy=std::abs(M.ResidualJ());
    CHECK(Volume<1.e-12 && Energy<1.e-7);
    PeakEnergyJ=std::max(PeakEnergyJ,Energy);
    PeakVolumeM3=std::max(PeakVolumeM3,Volume);
}

void Run(Machine& M, int Steps, double WindMps=0., double Dt=Machine::Step)
{
    for (int N=0; N<Steps; ++N)
    {
        const double Angle=M.Angle, Lost=M.LostJ, Upper=M.Tanks.UpperM3, Height=M.Height;
        M.Solve(Dt,WindMps);
        Audit(M);
        const auto& R=M.Meter;
        CHECK(R.Water.Valid && R.Water.FlowM3s>=0. && R.Return.FlowM3s<=0.);
        CHECK(Near(Upper-M.Tanks.UpperM3,(R.Water.FlowM3s+R.Return.FlowM3s)*Dt));
        CHECK(Near(R.Water.ShaftJ,9806.65*R.Water.FlowM3s*R.Water.NetHeadM*.70*Dt));
        CHECK(R.ShaftW*Dt<=R.Water.ShaftJ+R.WindW*Dt+1.e-9);
        CHECK(Near(R.ShaftW*Dt,R.DriveNm*(M.Angle-Angle)));
        CHECK(M.Angle>=Angle && M.Angle-Angle<=Machine::MaxSpeed*Dt+1.e-10);
        CHECK(M.LostJ>=Lost-1.e-10 && Near(R.LiftW*Dt,Machine::Weight*(M.Height-Height)));
        if (M.Mode==Lift) CHECK(Near(M.Height-Height,(M.Angle-Angle)*Machine::Drum/M.Ratio));
        else
        {
            CHECK(R.Electric.Valid && R.Return.Valid && R.Return.PumpJ<=R.Electric.MotorJ+1.e-10);
            CHECK(Near(R.Electric.InputJ,19.*(M.Angle-Angle)));
        }
    }
}

Machine Build(int Opening=4, int Mode=Lift)
{
    Machine M;
    for (int N=0; N<4; ++N) CHECK(M.Command(Action::Snap));
    for (int N=0; N<Mode; ++N) CHECK(M.Command(Action::Select));
    for (int N=0; N<Opening; ++N) CHECK(M.Command(Action::Open));
    CHECK(M.Mode==Mode && M.Gate==Opening);
    Audit(M);
    return M;
}

void Connections()
{
    CHECK(!Fits(-1) && !Fits(5));
    for (int From=0; From<=int(Ports.size())+1; ++From)
    for (int To=0; To<=int(Ports.size())+1; ++To)
    {
        Network N;
        bool Match=false;
        for (const auto& L : Links) if (L[0]==From && L[1]==To) Match=true;
        CHECK(N.Connect(From,To)==Match);
        if (Match) CHECK(!N.Connect(From,To));
        else CHECK(!N.Used);
    }
    Machine M;
    CHECK(!M.Command(Action::Remove) && !M.Command(Action::Open) && !M.Command(Action::WindClutch));
    CHECK(!M.Command(Action::Select) && !M.Command(Action::Shift) && !M.Command(Action::Close));
    CHECK(M.Command(Action::Snap) && M.Command(Action::Snap) && !M.Command(Action::Open));
    CHECK(M.Command(Action::Snap) && !M.Command(Action::Select) && M.Command(Action::Open));
    CHECK(!M.Command(Action::Snap) && !M.Command(Action::Remove));
    CHECK(M.Command(Action::Close) && M.Command(Action::Snap) && !M.Command(Action::Snap));
    CHECK(M.Command(Action::Select) && !M.Command(Action::Remove) && !M.Command(Action::Shift));
    CHECK(M.Command(Action::Brake));
    for (int N=0; N<4; ++N) CHECK(M.Command(Action::Remove));
    CHECK(!M.Parts && M.Quiet());
    Audit(M);
}

void Hoist()
{
    Machine M=Build(1);
    Run(M,1);
    CHECK(M.Speed==0. && M.Height==0. && M.Meter.DriveNm>0. && M.Meter.ShaftW==0.);
    CHECK(M.Command(Action::Shift) && M.Ratio==6);
    Run(M,1);
    CHECK(M.Speed>0. && M.Height>0.);

    M=Build();
    CHECK(!M.Command(Action::Open));
    Run(M,1);
    const auto& R=M.Meter;
    std::printf("Full gate first step %.5f L/s, %.6f m gross, %.6f m net, %.3f W available, "
                "%.3f Nm, %.3f W shaft\n",R.Water.FlowM3s*1000.,R.Water.HeadM,R.Water.NetHeadM,
                R.Water.ShaftJ/Machine::Step,R.DriveNm,R.ShaftW);
    Run(M,59);
    Machine Slow=Build();
    CHECK(Slow.Command(Action::Shift));
    Run(Slow,60);
    CHECK(M.Height>Slow.Height && Slow.Speed>M.Speed);
    const double Held=M.Height, Loss=M.LostJ, Kinetic=M.KineticJ();
    CHECK(M.Command(Action::Brake) && M.Speed==0. && M.Gate==0 && Near(M.LostJ-Loss,Kinetic));
    CHECK(M.Advance(10.) && M.Height==Held && M.Quiet());
    Audit(M);

    for (int Ratio : {3,6})
    {
        Machine H=Build();
        if (Ratio==6) CHECK(H.Command(Action::Shift));
        int Steps=0;
        while (H.Height<Machine::Top && Steps<1800) { Run(H,1); ++Steps; }
        CHECK(H.Height==Machine::Top && H.Speed==0. && Near(H.Angle,15.*Ratio));
        std::printf("%d:1 top %.4f s, %.4f L transferred, %.4f J lifted, %.4f J losses\n",
                    Ratio,Steps*Machine::Step,1000.*(.9-H.Tanks.UpperM3),H.Height*Machine::Weight,H.LostJ);
        Run(H,60);
        CHECK(H.Meter.ShaftW==0. && H.Meter.LiftW==0. && H.Height==Machine::Top);
    }
}

void PowerRoute()
{
    Machine M=Build(4,Charge);
    Run(M,360);
    const double Charged=M.Cell.StoredJ;
    CHECK(Charged>250. && M.LightJ==0.);
    for (int N=0; N<4; ++N) CHECK(M.Command(Action::Close));
    CHECK(!M.Command(Action::Remove) && M.Command(Action::Select));
    Run(M,120);
    CHECK(M.Mode==Lamp && Near(M.LightJ,80.) && M.Speed==0. && M.Cell.StoredJ<Charged);
    const double Upper=M.Tanks.UpperM3, Stored=M.Cell.StoredJ;
    const auto LampStep=M.Meter.Electric;
    CHECK(M.Command(Action::Select) && M.Mode==ReturnPump);
    Run(M,60);
    CHECK(M.Tanks.UpperM3>Upper && M.Cell.StoredJ<Stored && M.Meter.Return.FlowM3s<0.);
    std::printf("After 6 s charge %.4f J, lamp %.4f V %.4f A %.4f J in 2 s, "
                "return %.5f L in 1 s from %.4f J battery debit\n",
                Charged,LampStep.VoltageV,LampStep.CurrentA,M.LightJ,
                1000.*(M.Tanks.UpperM3-Upper),Stored-M.Cell.StoredJ);
    Run(M,1800);
    CHECK(M.Quiet() && M.Cell.StoredJ==0. && M.Meter.Return.FlowM3s==0.);
    const auto Final=M.Tanks;
    CHECK(M.Advance(300.) && M.Tanks.UpperM3==Final.UpperM3 && Near(M.LightJ,80.));

    Machine Loop=Build(4,ReturnPump);
    Run(Loop,60*120);
    CHECK(Loop.Quiet() && Loop.Speed==0. && Loop.Tanks.UpperM3<1.e-10 && Loop.Cell.StoredJ==0.);
}

void WindAndClock()
{
    Machine M=Build(0,Charge);
    Run(M,60,10.);
    CHECK(M.WindJ==0. && M.Cell.StoredJ==0. && M.Command(Action::WindClutch));
    Run(M,60,-1.);
    CHECK(M.WindJ==0. && M.Speed==0.);
    Run(M,120,10.);
    CHECK(Near(M.WindJ,360.) && M.Cell.StoredJ>0. && M.Tanks.UpperM3==.9);
    CHECK(M.Command(Action::WindClutch));
    Run(M,120,10.);
    CHECK(M.Quiet() && Near(M.WindJ,360.) && M.Speed==0.);

    Machine Fine=Build();
    CHECK(Fine.Command(Action::WindClutch));
    Machine Hitch=Fine;
    constexpr double NaN=std::numeric_limits<double>::quiet_NaN();
    CHECK(!Fine.Advance(-1.) && !Fine.Advance(3601.) && !Fine.Advance(NaN) && !Fine.Advance(.1,NaN));
    CHECK(Fine.Debt==0. && Fine.Angle==0.);
    Run(Fine,120,10.);
    CHECK(Fine.Speed==Machine::MaxSpeed);
    CHECK(Hitch.Advance(2.,10.) && Near(Hitch.Debt,2.-16.*Machine::Step));
    CHECK(!Hitch.Command(Action::Close));
    for (int N=0; N<7; ++N) CHECK(Hitch.Advance(0.,10.));
    CHECK(Near(Hitch.Debt,0.) && Hitch.Angle==Fine.Angle && Hitch.Height==Fine.Height &&
          Hitch.Tanks.UpperM3==Fine.Tanks.UpperM3 && Hitch.Speed==Fine.Speed &&
          Hitch.LostJ==Fine.LostJ && Hitch.WindJ==Fine.WindJ);
    Audit(Hitch);
}

void Uncertainty()
{
    for (int Hz : {30,60,120})
    {
        Machine M=Build();
        Run(M,Hz,0.,1./Hz);
        std::printf("1 s at %d Hz: %.8f m, %.8f rad/s, %.8f J lift, %.8f L delivered\n",
                    Hz,M.Height,M.Speed,M.Height*Machine::Weight,1000.*(.9-M.Tanks.UpperM3));
    }
}

void Cost(int Mode)
{
    const Machine Start=Build(4,Mode);
    constexpr int Repeats=200, Steps=300;
    double Sum=0.;
    const auto Begin=std::chrono::steady_clock::now();
    for (int N=0; N<Repeats; ++N)
    {
        Machine M=Start;
        for (int Step=0; Step<Steps; ++Step) M.Solve(Machine::Step,0.);
        Sum+=M.LostJ+M.Height+M.Cell.StoredJ+M.Tanks.UpperM3;
    }
    const auto Duration=std::chrono::steady_clock::now()-Begin;
    const double Ns=std::chrono::duration<double,std::nano>(Duration).count();
    std::printf("%s %d isolated steps %.2f ns/step checksum %.8f\n",
                Mode==Lift ? "Lift" : "Return pump",Steps*Repeats,Ns/(Steps*Repeats),Sum);
}
}

int main()
{
    Connections();
    Hoist();
    PowerRoute();
    WindAndClock();
    Uncertainty();
    std::printf("Peak absolute residual %.4g J and %.4g m3\n",PeakEnergyJ,PeakVolumeM3);
    Cost(Lift);
    Cost(ReturnPump);
}
