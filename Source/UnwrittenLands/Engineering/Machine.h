#pragma once

#include "Assembly.h"
#include "Hydraulics.h"
#include "Power.h"
#include "Distribution.h"
#include "Switchboard.h"
#include "Alternator.h"
#include "PumpDrive.h"
#include "Transmission.h"
#include "Reciprocator.h"

namespace Ingenuity
{
enum class Action { Snap, Remove, Open, Close, Shift, Select, Brake, WindClutch,
                    Circuit, Clutch, FloatStop, Alternator, PumpDrive };
enum Service { Lift, Charge, Lamp, ReturnPump, Saw, SinglePhase, StarBank, DeltaBank, Centrifugal };

struct Reading
{
    FWaterStep Water, Return;
    PowerStep Electric;
    DistributionStep Board;
    ACStep Alternating;
    PumpDriveStep Motor;
    double DriveNm=0., ShaftW=0., WindW=0., LiftW=0.;
    // Sight-glass displacement, in metres since the last control change.
    // Purely derived. Never used as a second store or restored as a reading.
    double DownM=0., UpM=0.;
};

struct Machine
{
    static constexpr double Step=1./60., Top=1.5, Drum=.1, Mass=35., GearEfficiency=.88;
    static constexpr double Weight=Mass*9.80665, MaxSpeed=9.;
    int Parts=0, Gate=0, Ratio=3, Mode=Lift;
    bool Wind=false, Unloaded=false, FloatStop=false;
    Wiring Circuit=Wiring::Off;
    static constexpr double LowM3=.70;
    bool LowWater() const { return FloatStop && Tanks.UpperM3<=LowM3; }
    bool Wired() const { return Mode==Charge && Circuit!=Wiring::Off && Circuit!=Wiring::Fault; }
    bool AC() const { return Mode>=SinglePhase && Mode<=DeltaBank; }
    bool BatteryLoad() const
    {
        return Wired() || Mode==Lamp || Mode==ReturnPump || Mode==Saw ||
            (Mode==Centrifugal && WaterDetail::ChangesBoth(Tanks,-WaterDetail::RoomM3(Tanks,false)));
    }
    double LampW(int Index) const
    {
        if (Index<0 || Index>2) return 0.;
        if (AC())
        {
            const int Bulbs=Mode==SinglePhase ? 2 : 3;
            return Index<Bulbs ? Meter.Alternating.RealW/Bulbs : 0.;
        }
        if (Index==0) return (Mode==Lamp ? Meter.Electric.LampJ : Meter.Board.A.LampJ)/Step;
        return Index==1 ? Meter.Board.B.LampJ/Step : 0.;
    }
    FTanks Tanks;
    Battery Cell;
    Reciprocator Tool;
    double Speed=0., Angle=0., Height=0., LostJ=0., LightJ=0., WindJ=0., Debt=0.;
    Reading Meter; // derived from the last completed step, never restored as live data

    double Inertia() const
    {
        const auto& Train=WinchTrain(Ratio==6);
        return Train.Inertia()+((Mode==Lift && !Unloaded) ?
            Train.ReflectedInertia(DrumShaft,Mass*Drum*Drum) : 0.);
    }
    double KineticJ() const { return .5*Inertia()*Speed*Speed; }
    double ResidualJ() const
    {
        return PotentialJ(FTanks{})+WindJ-PotentialJ(Tanks)-KineticJ()-
               Weight*Height-Cell.StoredJ-LostJ-LightJ-Tool.WorkJ();
    }
    bool Valid() const
    {
        return Fits(Parts) && Gate>=0 && Gate<=4 && (Ratio==3 || Ratio==6) &&
            Mode>=Lift && Mode<=Centrifugal && (Parts==4 || Mode==Lift) &&
            Circuit>=Wiring::Off && Circuit<=Wiring::Fault && (Circuit==Wiring::Off || Mode==Charge) &&
            (Parts>=3 || (!Unloaded && !FloatStop)) && (!LowWater() || Gate==0) &&
            Tool.Angle>=0. && Tool.Angle<1.e10 &&
            (Parts>=3 || (!Gate && !Wind && Speed==0.)) &&
            Tanks.Valid() && Tanks.UpperBaseM==1.5 && Tanks.LowerBaseM==0. &&
            std::abs(Tanks.UpperM3+Tanks.LowerM3-1.)<1.e-9 &&
            Cell.StoredJ>=0. && Cell.StoredJ<=BatteryCapacityJ &&
            Speed>=0. && Speed<=MaxSpeed && Height>=0. && Height<=Top &&
            Angle>=0. && Angle<1.e10 && Debt>=0. && Debt<=3600. && (!Quiet() || Debt<Step) &&
            LostJ>=0. && LightJ>=0. && WindJ>=0. && WindJ<1.e10 &&
            std::abs(ResidualJ())<1.e-5+WindJ*1.e-9;
    }
    void Stop()
    {
        LostJ+=KineticJ();
        Speed=0.;
        Meter={};
    }
    bool Connect(const Switchboard& Board)
    {
        if (Parts!=4 || Debt>=Step) return false;
        const auto Topology=Board.Resolve();
        if (!Topology) return false;
        if (Mode!=Charge) { Stop(); Mode=Charge; }
        Circuit=*Topology;
        Meter={};
        return true;
    }
    bool Command(Action A)
    {
        if (Debt>=Step) return false; // resolve earlier work before changing topology
        switch (A)
        {
        case Action::Snap:
            if (!Fits(Parts+1) || Gate || Speed!=0. || Wind) return false;
            ++Parts;
            break;
        case Action::Remove:
            // Disassemble in reverse order only. Packed modules keep their stores.
            if (!Parts || Gate || Speed!=0. || Wind || Mode!=Lift) return false;
            --Parts;
            if (Parts<3) Unloaded=FloatStop=false;
            break;
        case Action::Open:
            if (Parts<3 || Gate>=4 || LowWater()) return false;
            ++Gate;
            break;
        case Action::Close:
            if (!Gate) return false;
            --Gate;
            break;
        case Action::Shift:
            if (Parts<3 || Mode!=Lift) return false;
            Stop();
            Ratio=Ratio==3 ? 6 : 3;
            break;
        case Action::Select:
            if (Parts<4) return false;
            Stop();
            Mode=Mode>=Saw ? Lift : Mode+1;
            Circuit=Wiring::Off;
            break;
        case Action::Alternator:
            if (Parts!=4) return false;
            if (!AC()) Stop();
            Mode=Mode==SinglePhase ? StarBank : Mode==StarBank ? DeltaBank : SinglePhase;
            Circuit=Wiring::Off;
            break;
        case Action::PumpDrive:
            if (Parts!=4 || Mode==Centrifugal) return false;
            Stop();
            Mode=Centrifugal;
            Circuit=Wiring::Off;
            break;
        case Action::Brake:
            Stop();
            Gate=0;
            Wind=false;
            Mode=Lift;
            Circuit=Wiring::Off;
            Unloaded=false;
            break;
        case Action::Circuit:
            if (Parts<4) return false;
            // Moving the selector into generator service brakes the old
            // drive. Rewiring the load alone does not arrest the shaft.
            return Connect(Switchboard::From(Circuit==Wiring::Fault ? Wiring::Off : Wiring(int(Circuit)+1)));
        case Action::Clutch:
            if (Parts<3) return false;
            Stop(); // synchronizing brake accounts for the old reflected mass
            Unloaded=!Unloaded;
            break;
        case Action::FloatStop:
            if (Parts<3) return false;
            FloatStop=!FloatStop;
            if (LowWater()) Gate=0;
            break;
        case Action::WindClutch:
            if (Parts<3) return false;
            Wind=!Wind;
            break;
        default: return false;
        }
        Meter={};
        return true;
    }
    bool Quiet() const
    {
        return Parts<3 || (!Wind && (!Gate || !WaterDetail::ChangesBoth(Tanks,WaterDetail::RoomM3(Tanks,true))) &&
            Speed==0. && (!BatteryLoad() || Cell.StoredJ==0.));
    }

    // Rigid flywheel, one-way clutch, ratcheted winch. Solve for the maximum
    // constant drive torque whose work over the actual angle fits the budget.
    // Acceleration is constant within one step. Brake at zero instead of reversing.
    void Solve(double Dt, double WindMps)
    {
        const auto Transfer=Turbine(Tanks,Gate*.25,Dt);
        Drive(Dt,WindMps,Transfer);
    }

private:
    friend struct FStoreDrive;
    // One admitted transfer only. Its two stores have already changed. The
    // closed fixture admits locally, the paired adapter uses a Core receipt.
    void Drive(double Dt, double WindMps, const FWaterStep& Transfer)
    {
        Reading R;
        R.Water=Transfer;
        R.WindW=Wind ? WindPowerW(WindMps) : 0.;
        WindJ+=R.WindW*Dt;
        const double Supply=R.Water.ShaftJ+R.WindW*Dt;
        const double Bearing=.8+1.35*Speed;
        const auto& Train=WinchTrain(Ratio==6);
        const double Load=Unloaded ? 0. : Mode==Lift ?
            Train.ReflectedLoad(DrumShaft,Weight*Drum) : 19.;
        const double Resistance=Bearing+Load;
        const double I=Inertia();
        const double A=.5*Dt*Dt/I, B=Speed*Dt-A*Resistance;
        const double Root=std::sqrt(B*B+4.*A*Supply);
        const double Limit=std::min(65., .23*R.Water.ShaftJ/Dt+.25*R.WindW);
        const double Torque=Supply<=0. ? 0. :
            std::min(Limit,B>=0. ? 2.*Supply/(B+Root) : (Root-B)/(2.*A));
        const double Alpha=(Torque-Resistance)/I;
        const double TravelTime=Speed+Alpha*Dt<0. ? -Speed/Alpha : Dt;
        const double Accelerate=Speed+Alpha*Dt>MaxSpeed ? (MaxSpeed-Speed)/Alpha : TravelTime;
        const double FreeTurn=std::max(0.,(Speed+.5*Alpha*Accelerate)*Accelerate+
                                      MaxSpeed*(TravelTime-Accelerate));
        const double Before=KineticJ();
        const bool AtStop=Mode==Lift && !Unloaded && FreeTurn>=(Top-Height)*Ratio/Drum;
        const double Turn=AtStop ? (Top-Height)*Ratio/Drum : FreeTurn;
        Speed=AtStop ? 0. : std::clamp(Speed+Alpha*Dt,0.,MaxSpeed);
        Angle+=Turn;
        R.DriveNm=Torque;
        R.ShaftW=Torque*Turn/Dt;
        const double Work=Load*Turn;
        // Rejected flow work, bearing heat and any hard-stop or governor loss.
        const double Slip=Supply-Torque*Turn;
        const double Brake=Before+(Torque-Resistance)*Turn-KineticJ();
        LostJ+=R.Water.LossJ+Slip+Bearing*Turn+Brake;
        if (Mode==Lift)
        {
            const double Old=Height;
            if (!Unloaded) Height=AtStop ? Top : std::min(Top,Height-Turn*Drum*Train.Ratio(DrumShaft));
            R.LiftW=Weight*(Height-Old)/Dt;
            LostJ+=Work-R.LiftW*Dt;
        }
        else if (AC())
        {
            // The alternator replaces the DC regulator. The same 18 ohm
            // elements are paired on one phase or split across three.
            ACSpec Spec;
            if (Mode!=SinglePhase)
            {
                Spec.Layout=Mode==StarBank ? ACLayout::Wye : ACLayout::Delta;
                Spec.BranchOhm=18.;
            }
            double Remaining=Work;
            R.Alternating=RunAC(Remaining,Angle-Turn,Angle,Dt,Spec);
            LightJ+=R.Alternating.UsefulJ;
            LostJ+=Remaining+R.Alternating.CopperJ+R.Alternating.ConversionJ;
        }
        else if (Mode==Centrifugal)
        {
            // The existing regulator supplies the armature. This motor's
            // own copper and shaft balance replaces the fixed efficiency.
            DCSpec SupplySpec;
            SupplySpec.MotorEfficiency=1.;
            SupplySpec.MotorW=PumpDemandW(Tanks,SupplySpec.BusV,Dt);
            R.Electric=RunDC(Cell,Work,DCLoad::Motor,Dt,SupplySpec);
            double Remaining=R.Electric.MotorJ;
            R.Motor=RunPumpDrive(Tanks,Remaining,SupplySpec.BusV,Dt);
            R.Return=R.Motor.Water;
            R.Electric.HeatJ+=R.Motor.MotorHeatJ+Remaining;
            R.Electric.MotorJ=R.Return.PumpJ;
            LostJ+=R.Electric.HeatJ+R.Return.LossJ;
        }
        else
        {
            const auto Switch=Mode==Lamp ? DCLoad::Lamp : Mode>=ReturnPump ? DCLoad::Motor : DCLoad::Off;
            if (Mode==Charge && Circuit!=Wiring::Off)
            {
                R.Board=Distribute(Cell,Work,Circuit,Dt);
                R.Electric=R.Board.Electric;
            }
            else R.Electric=RunDC(Cell,Work,Switch,Dt);
            const double Cut=Mode==Saw ? Tool.Advance(R.Electric.MotorJ,Dt) : 0.;
            R.Return=Pump(Tanks,Mode==ReturnPump ? R.Electric.MotorJ : 0.,Dt);
            LightJ+=R.Electric.LampJ;
            LostJ+=R.Electric.HeatJ+R.Return.LossJ+(R.Electric.MotorJ-R.Return.PumpJ-Cut);
        }
        if (LowWater()) Gate=0; // normally closed float, one fixed step of travel at most
        R.DownM=Meter.DownM+std::max(0.,R.Water.VelocityMs)*Dt;
        R.UpM=Meter.UpM+std::max(0.,-R.Return.VelocityMs)*Dt;
        Meter=R;
    }

public:
    // Negative wind denotes unavailable. The owner submits elapsed simulation
    // time, never viewport visibility. Retain unpaid steps and reject invalid time.
    bool Advance(double Seconds, double WindMps=-1.)
    {
        if (!(Seconds>=0. && Seconds<=3600.-Debt) || !std::isfinite(WindMps)) return false;
        if (Quiet()) { Debt=0.; Meter={}; return true; }
        Debt+=Seconds;
        for (int N=0; N<16 && Debt+1.e-12>=Step; ++N)
        {
            Solve(Step,WindMps);
            Debt=std::max(0.,Debt-Step);
            if (Quiet()) { Debt=0.; break; }
        }
        return true;
    }
};
}
