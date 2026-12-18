#include "../../Source/UnwrittenLands/Engineering/PumpDrive.h"
#include "../../Source/UnwrittenLands/Engineering/Power.h"
#include "../../Source/UnwrittenLands/Engineering/Transmission.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity;

namespace
{
constexpr double Dt=1./60., Gamma=9806.65;
double PeakMassKg=0., PeakErrorJ=0.;

void Check(bool Pass,int Line,const char* Test)
{
    if (!Pass)
    {
        std::fprintf(stderr,"FAIL PumpDrive.cpp:%d %s\n",Line,Test);
        std::exit(1);
    }
}
#define CHECK(X) Check((X),__LINE__,#X)
bool Near(double A,double B,double Tol=1.e-8) { return std::abs(A-B)<Tol; }

PumpDriveStep Run(FTanks& T,double& Budget,double V=24.,double Time=Dt,const PumpDriveSpec& S={})
{
    const auto Before=T;
    const double Start=Budget;
    const auto P=RunPumpDrive(T,Budget,V,Time,S);
    const auto& W=P.Water;
    CHECK(P.Valid && W.Valid && T.Valid());
    CHECK(T.UpperBaseM==Before.UpperBaseM && T.LowerBaseM==Before.LowerBaseM);
    const double Volume=T.UpperM3-Before.UpperM3;
    CHECK(Volume>=0. && Near(Volume,-W.FlowM3s*Time,1.e-15));
    CHECK(Near(W.VelocityMs,W.FlowM3s/S.PipeAreaM2));
    CHECK(Near(W.HeadM,.5*(T.HeadM()+Before.HeadM())) && Near(W.PressurePa,Gamma*W.HeadM));
    CHECK(Budget>=0. && P.InputJ>=0. && P.InputJ<=Start && Near(Start-Budget,P.InputJ));
    CHECK(P.RunS>=0. && P.RunS<=Time);
    CHECK(P.CurrentA>=0. && P.CurrentA<=S.LimitA && P.VoltageV>=0. && P.VoltageV<=V+1.e-12);
    const double Watts=P.VoltageV*P.CurrentA;
    CHECK(Watts<=std::min(Start/Time,S.ControllerW)+1.e-10);
    CHECK(Near(P.InputJ,Watts*P.RunS) && Near(P.BackEmfV,S.MotorK*P.SpeedRadS));
    CHECK(Near(P.VoltageV,P.BackEmfV+S.ArmatureOhm*P.CurrentA));
    CHECK(Near(P.TorqueNm,S.MotorK*P.CurrentA));
    CHECK(Near(P.MotorHeatJ,(P.CurrentA*P.CurrentA*S.ArmatureOhm+S.BearingNm*P.SpeedRadS)*P.RunS));
    CHECK(Near((P.TorqueNm-S.BearingNm)*P.SpeedRadS*P.RunS,W.PumpJ));
    CHECK(W.ShaftJ==0. && W.LossJ>=0. && P.MotorHeatJ>=0. && P.PumpHeatJ>=0. && P.PipeHeatJ>=0.);
    CHECK(Near(W.LossJ,P.PumpHeatJ+P.PipeHeatJ));
    CHECK(Near(W.PumpJ,W.LossJ+W.DeltaPotentialJ));
    CHECK(Near(W.DeltaPotentialJ,PotentialJ(T)-PotentialJ(Before)));
    CHECK(P.ValveClosed==(W.FlowM3s==0.));
    PeakMassKg=std::max(PeakMassKg,1000.*std::abs(Volume+T.LowerM3-Before.LowerM3));
    PeakErrorJ=std::max(PeakErrorJ,std::abs(Start-Budget-P.MotorHeatJ-W.LossJ-PotentialJ(T)+PotentialJ(Before)));
    CHECK(PeakMassKg<1.e-10 && PeakErrorJ<1.e-8);
    if (P.RunS==0.)
    {
        CHECK(P.InputJ==0. && Start==Budget && Volume==0.);
        return P;
    }
    CHECK(!P.PressureTrip && P.RequiredRatingPa<=S.RatingPa);
    CHECK(P.Stalled==(P.SpeedRadS==0.));
    if (!P.Stalled)
        CHECK(Near(P.VoltageV,V,1.e-6) || Near(P.CurrentA,S.LimitA,1.e-6) ||
              Near(Watts,std::min(Start/Time,S.ControllerW),1.e-6));
    const double Rate=-W.FlowM3s*Time/P.RunS;
    CHECK(Near(P.PumpPressurePa/Gamma,S.Shutoff*P.SpeedRadS*P.SpeedRadS-S.Droop*Rate*Rate));
    if (P.ValveClosed)
        CHECK(P.PumpPressurePa<=Gamma*W.HeadM+1.e-8);
    else
    {
        CHECK(P.SpeedRadS>0. && !P.Stalled);
        const double Speed=Rate/S.PipeAreaM2;
        const double DropPa=500.*S.PipeK*Speed*Speed;
        CHECK(Near(P.PumpPressurePa,W.PressurePa+DropPa));
        CHECK(Near(P.PipeHeatJ,Rate*DropPa*P.RunS));
        const double HydraulicJ=P.PumpPressurePa*Rate*P.RunS;
        const double DragJ=S.WetDrag*P.SpeedRadS*P.SpeedRadS*P.RunS;
        CHECK(Near(HydraulicJ,S.Efficiency*(W.PumpJ-DragJ)));
    }
    return P;
}

void Boundaries()
{
    double Budget=100.;
    FTanks T;
    const auto Start=T;
    const double Demand=PumpDemandW(T,24.,Dt);
    CHECK(Near(Demand,100.) && PotentialJ(T)==PotentialJ(Start));
    const auto Design=Run(T,Budget);
    CHECK(Design.Water.FlowM3s<-.0022 && Design.Water.FlowM3s>-.0023);
    CHECK(Design.SpeedRadS>220. && Design.SpeedRadS<230. && Design.PipeHeatJ>0.);
    std::printf("2.3 m head %.6f V %.6f A %.6f rad/s %.6f Nm %.6f kPa %.6f L/s "
                "%.6f W input %.6f W shaft %.6f W lifted\n",
                Design.VoltageV,Design.CurrentA,Design.SpeedRadS,Design.TorqueNm,
                Design.PumpPressurePa*.001,Design.Water.FlowM3s*1000.,Design.InputJ/Dt,
                Design.Water.PumpJ/Dt,Design.Water.DeltaPotentialJ/Dt);
    FTanks HighDatum{.9,.1,2.,.5};
    const auto Shifted=Run(HighDatum,Budget);
    CHECK(Shifted.Water.FlowM3s==Design.Water.FlowM3s && Shifted.InputJ==Design.InputJ);

    PumpDriveSpec S;
    T=Start;
    double Empty=0.;
    CHECK(Run(T,Empty).InputJ==0. && Run(T,Budget,0.).InputJ==0.);
    S.LimitA=0.;
    CHECK(Run(T,Budget,24.,Dt,S).InputJ==0.);
    S={};
    S.Locked=true;
    const auto Seized=Run(T,Budget,24.,Dt,S);
    CHECK(Seized.Stalled && Seized.CurrentA==6. && Seized.InputJ>0.);
    CHECK(Near(Seized.MotorHeatJ,Seized.InputJ) && Seized.Water.PumpJ==0.);
    CHECK(Near(PumpDemandW(T,24.,Dt,S),28.8));
    S={};
    const auto Slow=Run(T,Budget,.05);
    CHECK(Slow.Stalled && Slow.CurrentA>0. && Slow.ValveClosed);
    const auto Closed=Run(T,Budget,12.);
    CHECK(!Closed.Stalled && Closed.ValveClosed && Closed.PumpHeatJ>0.);
    CHECK(Closed.PumpPressurePa<Closed.Water.PressurePa && T.UpperM3==Start.UpperM3);
    S.RatingPa=30000.;
    const auto Trip=Run(T,Budget,24.,Dt,S);
    CHECK(Trip.PressureTrip && Trip.RequiredRatingPa>S.RatingPa && Trip.InputJ==0.);
    CHECK(PumpDemandW(T,24.,Dt,S)==0.);
    S={};
    S.LimitA=1.;
    const auto Limited=Run(T,Budget,24.,Dt,S);
    CHECK(Near(Limited.CurrentA,1.) && Limited.VoltageV<24.);
    CHECK(Limited.Water.FlowM3s<0. && Limited.Water.FlowM3s>Design.Water.FlowM3s);

    for (FTanks Stop : {FTanks{.45,0.},FTanks{1.,.3},FTanks{.25,.75,0.,0.}})
        CHECK(Run(Stop,Budget).InputJ==0. && PumpDemandW(Stop,24.,Dt)==0.);
    for (FTanks Short : {FTanks{.5,.00001},FTanks{.99999,.55}})
    {
        const auto Last=Run(Short,Budget,24.,.5);
        CHECK(Last.RunS>0. && Last.RunS<.01 && Near(-Last.Water.FlowM3s*.5,.00001));
        CHECK(Short.UpperM3==1. || Short.LowerM3==0.);
        CHECK(Run(Short,Budget).InputJ==0.);
    }
    T=Start;
    S={};
    S.PipeK=0.;
    S.Efficiency=1.;
    const auto Smooth=Run(T,Budget,24.,Dt,S);
    CHECK(Smooth.PipeHeatJ==0. && Smooth.Water.FlowM3s<Design.Water.FlowM3s);

    // Two demands share the same finite allocation. The second can see
    // only the remainder, even though it could lift water with a fresh 1 J.
    Budget=1.;
    T=Start;
    const auto First=Run(T,Budget);
    CHECK(First.Water.FlowM3s<0. && Near(First.InputJ,1.));
    const auto Second=Run(T,Budget);
    CHECK(Second.Water.FlowM3s==0. && First.InputJ+Second.InputJ<=1.);
}

void Reject()
{
    FTanks T;
    double Budget=1.;
    const double Nan=std::numeric_limits<double>::quiet_NaN();
    for (double Bad : {-1.,Nan,std::numeric_limits<double>::infinity()})
    {
        double Invalid=Bad;
        CHECK(!RunPumpDrive(T,Invalid,24.,Dt).Valid);
        CHECK(!RunPumpDrive(T,Budget,Bad,Dt).Valid);
        CHECK(!RunPumpDrive(T,Budget,24.,Bad).Valid);
        for (auto Field : {&PumpDriveSpec::MotorK,&PumpDriveSpec::ArmatureOhm,&PumpDriveSpec::BearingNm,
                           &PumpDriveSpec::LimitA,&PumpDriveSpec::ControllerW,&PumpDriveSpec::Shutoff,
                           &PumpDriveSpec::Droop,&PumpDriveSpec::WetDrag,&PumpDriveSpec::Efficiency,
                           &PumpDriveSpec::PipeAreaM2,&PumpDriveSpec::PipeK,&PumpDriveSpec::RatingPa})
        {
            PumpDriveSpec S;
            S.*Field=Bad;
            CHECK(!RunPumpDrive(T,Budget,24.,Dt,S).Valid);
        }
    }
    CHECK(!RunPumpDrive(T,T.UpperM3,24.,Dt).Valid);
    CHECK(!RunPumpDrive(T,Budget,24.,0.).Valid && !RunPumpDrive(T,Budget,49.,Dt).Valid);
    FTanks Broken{.5,1.1};
    CHECK(!RunPumpDrive(Broken,Budget,24.,Dt).Valid);
    PumpDriveSpec S;
    S.Efficiency=1.01;
    CHECK(!RunPumpDrive(T,Budget,24.,Dt,S).Valid);
    CHECK(Budget==1. && T.UpperM3==.9 && T.LowerM3==.1);
}

void Sweep()
{
    int Points=0;
    for (double Time : {Dt,.5})
        for (int H=0; H<=27; ++H)
        {
            const double Head=H*.125, Upper=.5+.5*std::max(0.,Head-2.5);
            const FTanks Start{Upper,1.-Upper,std::min(Head,2.5),0.};
            for (double SupplyW : {0.,1.,8.,35.,70.,150.})
            {
                double Prev=0.;
                for (int V=0; V<=32; ++V)
                {
                    auto T=Start;
                    double Budget=Time*SupplyW;
                    const auto P=Run(T,Budget,.75*V,Time);
                    CHECK(!P.PressureTrip && P.Water.FlowM3s<=Prev+1.e-12);
                    Prev=P.Water.FlowM3s;
                    if (SupplyW==150.) CHECK(Near(P.InputJ/Time,PumpDemandW(Start,.75*V,Time)));
                    ++Points;
                }
            }
        }
    std::printf("%d operating points, peak residual %.4g J %.4g kg\n",Points,PeakErrorJ,PeakMassKg);
}

// The first claimant can lift a crate through the geared winch. Only the
// remaining finite turbine output charges the cell. Close the gate before
// pumping, and measure how much water that same cell can lift back uphill.
struct Cycle { double LiftJ=0., RecoveredL=0., ReleasedJ=0., RestoredJ=0.; };

Cycle Compete(double WinchFraction)
{
    FTanks Tanks;
    Battery Cell;
    Cycle C;
    double Heat=0.;
    constexpr double Weight=35.*9.80665;
    const auto& Gear=WinchTrain(false);
    const double Reflected=Gear.ReflectedLoad(DrumShaft,Weight*.1);
    const std::array Loads={ShaftLoad{DrumShaft,Weight*.1}};
    for (int I=0; I<180; ++I)
    {
        const auto Down=Turbine(Tanks,1.,Dt);
        const auto Lifted=Gear.Work(WinchFraction*Down.ShaftJ/Reflected,Down.ShaftJ,Loads);
        CHECK(Lifted.Valid);
        const auto E=RunDC(Cell,Down.ShaftJ-Lifted.InputJ,DCLoad::Off,Dt);
        CHECK(E.Valid);
        Heat+=Down.LossJ+Lifted.LossJ+E.HeatJ;
        C.LiftJ+=Lifted.UsefulJ;
        C.ReleasedJ-=Down.DeltaPotentialJ;
    }
    const double Low=Tanks.UpperM3;
    DCSpec Source;
    Source.MotorEfficiency=1.; // ideal DC converter, this drive owns the motor losses
    for (int I=0; I<600 && Cell.StoredJ>1.e-9; ++I)
    {
        Source.MotorW=PumpDemandW(Tanks,Source.BusV,Dt);
        const auto E=RunDC(Cell,0.,DCLoad::Motor,Dt,Source);
        CHECK(E.Valid && E.InputJ==0. && E.BatteryDeltaJ<0.);
        double Allocation=E.LoadJ;
        const auto P=Run(Tanks,Allocation);
        Heat+=E.HeatJ+P.MotorHeatJ+P.Water.LossJ+Allocation;
        C.RestoredJ+=P.Water.DeltaPotentialJ;
    }
    C.RecoveredL=1000.*(Tanks.UpperM3-Low);
    CHECK(Cell.StoredJ<1.e-9 && Tanks.UpperM3<.9 && Near(Tanks.UpperM3+Tanks.LowerM3,1.));
    CHECK(C.RestoredJ>0. && C.RestoredJ+C.LiftJ<C.ReleasedJ);
    CHECK(Near(C.ReleasedJ,C.LiftJ+C.RestoredJ+Heat+Cell.StoredJ));
    CHECK(Near(PotentialJ(FTanks{})-PotentialJ(Tanks),Heat+Cell.StoredJ+C.LiftJ));
    std::printf("Gate 3 s: %.6f J released, %.6f m crate lift, %.6f L returned, %.6f J restored\n",
                C.ReleasedJ,C.LiftJ/Weight,C.RecoveredL,C.RestoredJ);
    return C;
}

void Cost()
{
    constexpr int Count=60000;
    double Total=0.;
    const auto Start=std::chrono::steady_clock::now();
    for (int I=0; I<Count; ++I)
    {
        FTanks Tanks{.05+(I%90)*.01,.95-(I%90)*.01};
        double Available=(60.+I%61)*Dt;
        const auto P=RunPumpDrive(Tanks,Available,24.,Dt);
        CHECK(P.Valid);
        Total+=P.Water.DeltaPotentialJ;
    }
    const auto Elapsed=std::chrono::steady_clock::now()-Start;
    std::printf("%d drive solves %.2f ns/step checksum %.6f J\n",Count,
                std::chrono::duration<double,std::nano>(Elapsed).count()/Count,Total);
}
}

int main()
{
    Boundaries();
    Reject();
    Sweep();
    const auto A=Compete(0.), B=Compete(.65);
    CHECK(A.ReleasedJ==B.ReleasedJ && A.LiftJ==0. && B.LiftJ>0. && A.RecoveredL>B.RecoveredL);
    Cost();
}
