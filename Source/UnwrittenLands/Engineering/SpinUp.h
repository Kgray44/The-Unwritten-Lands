#pragma once
#include "PumpDrive.h"
#include "Reciprocator.h"
#include "Power.h"
#include <array>
#include <numbers>

namespace Ingenuity
{
// Exact critically damped response between target changes. Carry velocity
// through a reversal. Snap to rest only below the resolution of the guide.
struct Slide
{
    double At=0.,Rate=0.;
    bool Moving(double Target) const {return At!=Target || Rate!=0.;}
    void To(double Target,double Frequency,double Dt)
    {
        if (!Moving(Target) || Dt<=0.) return;
        const double Error=At-Target, B=Rate+Frequency*Error, E=std::exp(-Frequency*Dt);
        At=Target+(Error+B*Dt)*E;
        Rate=(Rate-Frequency*B*Dt)*E;
        if (std::abs(At-Target)<.0005 && std::abs(Rate)<.01) {At=Target;Rate=0.;}
    }
};

// The two return settings run the same impeller at different regulator
// limits. Use armature torque and the pump curve at the midpoint speed.
// Shaft work includes an explicit flywheel term, even before lift starts.
struct Impeller
{
    static constexpr double J=.00072; // kg m²
    double Speed=0.,Angle=0.;
    double Energy() const {return .5*J*Speed*Speed;}

    PumpDriveStep Turn(FTanks& T,double BudgetJ,double Volts,double Dt,bool Connected)
    {
        using namespace WaterDetail;
        const PumpDriveSpec S;
        PumpDriveStep R;
        if (!(Dt>0. && Dt<=.05 && BudgetJ>=0. && BudgetJ<=5000.*Dt &&
              Volts>=0. && Volts<=48. && Speed>=0. && Speed<=550. && T.Valid())) return R;
        const double Room=RoomM3(T,false),Stage=T.HeadM();
        const bool Wet=Connected && Stage>=0. && ChangesBoth(T,-Room);
        const double Watts=Wet ? std::min(BudgetJ/Dt,S.ControllerW) : 0.;
        const double Pipe=S.PipeK/(2.*G*S.PipeAreaM2*S.PipeAreaM2);
        const double Prior=Energy();
        struct Point {double I,Q,Load,Head,Net;};
        auto At=[&](double W)
        {
            const double E=S.MotorK*W;
            const double Current=Watts<=0. ? 0. : std::min({S.LimitA,std::max(0.,(Volts-E)/S.ArmatureOhm),
                2.*Watts/(E+std::sqrt(E*E+4.*S.ArmatureOhm*Watts))});
            const double Shut=S.Shutoff*W*W;
            const double Excess=Shut-Stage;
            double Q=0.;
            if (Wet && Excess>0.)
                Q=std::min(Room/Dt,2.*Excess/(Dt+std::sqrt(Dt*Dt+4.*(Pipe+S.Droop)*Excess)));
            if (!ChangesBoth(T,-Q*Dt)) Q=0.;
            const double Head=Q>0. ? Stage+Q*Dt+Pipe*Q*Q : Shut;
            const double Drag=S.WetDrag*W+(Connected ? S.BearingNm : .16);
            const double Load=Drag+(W>0. ? WeightNPerM3*Q*Head/(W*S.Efficiency) : 0.);
            return Point{Current,Q,Load,Head,S.MotorK*Current-Load};
        };
        const double Start=Speed;
        // Root is unique as I falls and load increases with speed. If
        // standstill occurs within this interval, shorten the rotation.
        double Lo=0.,Hi=Start+S.MotorK*S.LimitA*Dt/J;
        const auto Half=At(.5*Start);
        const bool Stop=J*Start+Half.Net*Dt<=0.;
        if (!Stop) for (int I=0;I<39;++I)
        {
            const double Trial=.5*(Lo+Hi);
            if (J*(Trial-Start)<Dt*At(.5*(Start+Trial)).Net) Lo=Trial; else Hi=Trial;
        }
        const double End=Stop ? 0. : .5*(Lo+Hi);
        const double W=.5*(Start+End);
        const auto P=At(W);
        const double Run=Stop && Half.Net<0. ? J*Start/(-Half.Net) : Dt;
        R.RequiredRatingPa=WeightNPerM3*std::max(Stage+2.*P.Q*Run,S.Shutoff*W*W);
        if (R.RequiredRatingPa>S.RatingPa && Connected)
        {
            // Isolate and brake, without changing either store.
            auto Trip=Turn(T,0.,0.,Dt,false);
            Trip.PressureTrip=true;
            return Trip;
        }
        R.Valid=true;
        R.RunS=Run;
        R.SpeedRadS=W;
        R.CurrentA=P.I; R.TorqueNm=P.I*S.MotorK;
        R.BackEmfV=S.MotorK*W;
        R.VoltageV=P.I>0. ? R.BackEmfV+P.I*S.ArmatureOhm : 0.;
        R.InputJ=std::min(BudgetJ,R.VoltageV*P.I*Run);
        R.Water=Transfer(T,-P.Q*Run,Dt,S.PipeAreaM2);
        R.ValveClosed=R.Water.FlowM3s==0.;
        R.PumpPressurePa=WeightNPerM3*P.Head;
        R.PipeHeatJ=WeightNPerM3*P.Q*Run*Pipe*P.Q*P.Q;
        R.PumpHeatJ=(R.PipeHeatJ+R.Water.DeltaPotentialJ)*(1./S.Efficiency-1.)+
            S.WetDrag*W*W*Run;
        R.Water.LossJ=R.PipeHeatJ+R.PumpHeatJ;
        R.Water.PumpJ=R.Water.DeltaPotentialJ+R.Water.LossJ;
        Speed=End;
        Angle=std::fmod(Angle+W*Run,2.*std::numbers::pi);
        R.KineticDeltaJ=Energy()-Prior;
        R.MotorHeatJ=R.InputJ-R.KineticDeltaJ-R.Water.PumpJ;
        return R;
    }
};

// The saw keeps its crank momentum when the supply is interrupted.
// Solve work against actual slider travel including a dead-centre crossing.
struct SawDrive
{
    static constexpr double J=.085;
    double Speed=0.;
    double Energy() const {return .5*J*Speed*Speed;}
    double Turn(Reciprocator& Tool,double Work,double Dt)
    {
        if (Speed==0. && Work==0.) return 0.;
        const double Available=Energy()+Work*Tool.BeltEfficiency;
        const double Start=Tool.WorkJ();
        const double Max=std::min(Tool.MaxRadS,Speed+Dt*55.);
        double Lo=0.,Hi=.5*(Speed+Max)*Dt;
        for (int I=0;I<36;++I)
        {
            const double D=.5*(Lo+Hi);
            const double End=std::max(0.,2.*D/Dt-Speed);
            const double Cost=Tool.CuttingN*Tool.Distance(Tool.Angle+D)-Start+Tool.DragNm*D+.5*J*End*End;
            if (Cost<=Available) Lo=D; else Hi=D;
        }
        Speed=std::max(0.,2.*Lo/Dt-Speed);
        if (Speed<1.e-6) Speed=0.;
        Tool.Angle+=Lo;
        return Tool.WorkJ()-Start;
    }
};

// Rendering history only. Stores already own all transferred water. The
// sight glass shows a tracer front in a primed pipe, never an extra tank.
struct FlowTrace
{
    static constexpr int Slices=12;
    std::array<double,26> Samples{};
    int Cursor=0,Remaining=0;
    double RiserCm=0.,Drain=0.,SprayM=0.,RiseM=0.;
    bool Active() const {return Remaining>0 || RiserCm>0.;}
    double At(double DropM) const
    {
        const double Frames=std::sqrt(2.*std::clamp(DropM,0.,.78)/9.80665)*60.;
        const int N=int(Frames),I=(Cursor+26-N)%26;
        return std::lerp(Samples[I],Samples[(I+25)%26],Frames-N);
    }
    void Step(double Dt,double Flow,double ReturnMs)
    {
        Cursor=(Cursor+1)%26;
        Samples[Cursor]=Flow;
        Remaining=Flow>0. ? 26 : std::max(0,Remaining-1);
        SprayM+=At(.78)*Dt/.006;
        if (ReturnMs>0.)
        {
            Drain=0.;
            RiseM+=ReturnMs*Dt;
            RiserCm=std::min(92.,RiserCm+100.*ReturnMs*Dt);
        }
        else if (RiserCm>0.)
        {
            RiserCm=std::max(0.,RiserCm-(Drain+.5*490.*Dt)*Dt);
            Drain+=490.*Dt;
            if (!RiserCm) RiseM=Drain=0.;
        }
    }
};

struct MillMotion
{
    bool Enabled=false,Braking=false;
    Slide Gate,Selector,Coupler;
    FlowTrace Flow;
    std::array<Slide,3> Filament{};
    bool Cooling() const
    {
        for (const auto& Bulb:Filament) if (Bulb.Moving(0.)) return true;
        return false;
    }
    Impeller Pump;
    SawDrive Saw;
    double Energy() const {return Pump.Energy()+Saw.Energy();}
    bool Active(int Target,int Circuit,bool Released) const
    {
        return Enabled && (Braking || Pump.Speed!=0. || Saw.Speed!=0. ||
            Gate.Moving(Target*.25) || Selector.Moving(Circuit) || Coupler.Moving(Released ? 1. : 0.));
    }
};
}
