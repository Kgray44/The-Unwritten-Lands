#pragma once

#include "Hydraulics.h"

namespace Ingenuity
{
// Quasisteady brushed DC motor and primed centrifugal pump. These are
// fixture settings, with SI motor constant Ke [V s/rad] = Kt [N m/A].
// No starting inertia, pressure transients, cavitation or thermal storage.
struct PumpDriveSpec
{
    double ArmatureOhm=.8, MotorK=.09, BearingNm=.018;
    double LimitA=6., ControllerW=100.;
    bool Locked=false; // seized rotor, current-limited copper heating
    // Pump head [m] = Shutoff * omega^2 - Droop * Q^2, Q in m³/s.
    // WetDrag * omega is the torque for internal circulation and drag.
    double Shutoff=.00008, Droop=300000., WetDrag=.00008, Efficiency=.72;
    double PipeAreaM2=.002, PipeK=4., RatingPa=60000.;

    bool Valid() const
    {
        return ArmatureOhm>=.01 && ArmatureOhm<=20. && MotorK>=.02 && MotorK<=1. &&
            BearingNm>=0. && BearingNm<=10. && LimitA>=0. && LimitA<=100. &&
            ControllerW>=0. && ControllerW<=5000. && Shutoff>=1.e-6 && Shutoff<=.001 &&
            Droop>=1.e5 && Droop<=1.e8 && WetDrag>=1.e-6 && WetDrag<=.01 &&
            Efficiency>=.01 && Efficiency<=1. && PipeAreaM2>=.0001 && PipeAreaM2<=.01 &&
            PipeK>=0. && PipeK<=100. && RatingPa>0. && RatingPa<=200000.;
    }
};

struct PumpDriveStep
{
    bool Valid=false, PressureTrip=false, Stalled=false, ValveClosed=true;
    // Electrical, shaft and impeller readings apply during RunS only.
    double RunS=0., VoltageV=0., CurrentA=0., BackEmfV=0., SpeedRadS=0., TorqueNm=0.;
    double InputJ=0., MotorHeatJ=0., PumpHeatJ=0., PipeHeatJ=0.;
    double PumpPressurePa=0., RequiredRatingPa=0.;
    // Dynamic variant only. InputJ = motor heat + pump work + change in rotor energy.
    double KineticDeltaJ=0.;
    // Water.FlowM3s and VelocityMs are signed averages over the whole
    // step. Water.PumpJ is shaft work including internal circulation.
    // InputJ = MotorHeatJ + Water.LossJ + Water.DeltaPotentialJ.
    FWaterStep Water;
};

// AvailableJ is the caller's *remaining* electrical allocation at the
// controller. No battery or generator is debited here. The ideal converter
// limits voltage, armature current and power simultaneously. An early
// float shutoff leaves the unused allocation available to the caller.
inline PumpDriveStep RunPumpDrive(FTanks& Tanks,double& AvailableJ,double MaxV,double Seconds,
                                  const PumpDriveSpec& Spec={})
{
    using namespace WaterDetail;
    if (!Tanks.Valid() || !Spec.Valid() || !(MaxV>=0. && MaxV<=48.) ||
        !(Seconds>=1.e-6 && Seconds<=1.) || !(AvailableJ>=0. && AvailableJ<=1.e9) ||
        &AvailableJ==&Tanks.UpperM3 || &AvailableJ==&Tanks.LowerM3 ||
        &AvailableJ==&Tanks.UpperBaseM || &AvailableJ==&Tanks.LowerBaseM) return {};

    const double Stage=Tanks.HeadM();
    const double Room=RoomM3(Tanks,false);
    const double Watts=std::min(Spec.ControllerW,AvailableJ/Seconds);
    PumpDriveStep Out;
    Out.Valid=true;
    Out.Water=Transfer(Tanks,0.,Seconds,Spec.PipeAreaM2);
    // A float disconnects the motor on an empty source or full receiver.
    // This uphill-only controller isolates a reversed reservoir pair.
    if (Room<=0. || Stage<0. || Watts==0. || MaxV==0. || Spec.LimitA==0.) return Out;

    const double LockedA=std::min({Spec.LimitA,MaxV/Spec.ArmatureOhm,std::sqrt(Watts/Spec.ArmatureOhm)});
    const double Friction=Spec.PipeK/(2.*G*Spec.PipeAreaM2*Spec.PipeAreaM2);
    const double Resistance=Spec.Droop+Friction;
    double Speed=0., Amps=LockedA, Rate=0.;
    const bool Stall=Spec.Locked || LockedA*Spec.MotorK<=Spec.BearingNm;
    if (!Stall)
    {
        // At fixed speed solve H_pump = stage + volume + friction * Q².
        // Moving volume V between two 1 m² tanks raises the final head by
        // 2V and the volume-averaged head by V. If either float opens
        // early, repeat with V fixed at Room and shorten the running time.
        // Q, Q/speed and system head are nondecreasing, so the required
        // torque, terminal voltage and power admit one bounded search.
        double High=MaxV/Spec.MotorK;
        const double BreakA=Spec.BearingNm/Spec.MotorK;
        Amps=BreakA;
        for (int I=0; I<44; ++I)
        {
            const double W=(Speed+High)*.5;
            const double Excess=Spec.Shutoff*W*W-Stage;
            double Q=0.;
            if (Excess>0.)
            {
                Q=2.*Excess/(Seconds+std::sqrt(Seconds*Seconds+4.*Resistance*Excess));
                if (Q*Seconds>Room) Q=std::sqrt((Excess-Room)/Resistance);
            }
            const double Head=Stage+std::min(Room,Q*Seconds)+Friction*Q*Q;
            const double LoadNm=Spec.WetDrag*W+WeightNPerM3*Q*Head/(Spec.Efficiency*W);
            const double Current=(Spec.BearingNm+LoadNm)/Spec.MotorK;
            const double Voltage=Spec.MotorK*W+Spec.ArmatureOhm*Current;
            if (Current<=Spec.LimitA && Voltage<=MaxV && Voltage*Current<=Watts)
            {
                Speed=W;
                Amps=Current;
                Rate=Q;
            }
            else High=W;
        }
    }

    const double Volume=std::min(Room,Rate*Seconds);
    const double ShutoffM=Spec.Shutoff*Speed*Speed;
    // Reject before connection if either static end pressure or blocked
    // discharge pressure at this operating speed exceeds the pipe rating.
    Out.RequiredRatingPa=WeightNPerM3*std::max(Stage+2.*Volume,ShutoffM);
    if (Out.RequiredRatingPa>Spec.RatingPa)
    {
        Out.PressureTrip=true;
        return Out;
    }

    Out.Stalled=Speed==0.;
    Out.RunS=Rate>0. ? std::min(Seconds,Room/Rate) : Seconds;
    Out.SpeedRadS=Speed;
    Out.CurrentA=Amps;
    Out.TorqueNm=Spec.MotorK*Amps;
    Out.BackEmfV=Spec.MotorK*Speed;
    Out.VoltageV=Out.BackEmfV+Spec.ArmatureOhm*Amps;
    Out.InputJ=std::min(AvailableJ,Out.VoltageV*Amps*Out.RunS);
    const double Remaining=AvailableJ-Out.InputJ;
    if (Out.InputJ<=0. || Remaining==AvailableJ) return {}; // unrepresentable debit

    FTanks Next=Tanks;
    Out.Water=Transfer(Next,-Volume,Seconds,Spec.PipeAreaM2);
    if (Volume>0. && Out.Water.FlowM3s==0.) return {}; // below store precision
    Out.ValveClosed=Volume==0.;
    Out.PumpPressurePa=WeightNPerM3*(Out.ValveClosed ? ShutoffM :
        Out.Water.HeadM+Friction*Rate*Rate);
    Out.PipeHeatJ=WeightNPerM3*Volume*Friction*Rate*Rate;
    const double HydraulicJ=Out.Water.DeltaPotentialJ+Out.PipeHeatJ;
    Out.PumpHeatJ=Spec.WetDrag*Speed*Speed*Out.RunS+HydraulicJ*(1./Spec.Efficiency-1.);
    Out.Water.LossJ=Out.PumpHeatJ+Out.PipeHeatJ;
    Out.Water.PumpJ=Out.Water.DeltaPotentialJ+Out.Water.LossJ;
    Out.MotorHeatJ=(Spec.ArmatureOhm*Amps*Amps+Spec.BearingNm*Speed)*Out.RunS;
    if (!Next.Valid() || std::abs(Out.InputJ-Out.MotorHeatJ-Out.Water.PumpJ)>1.e-8) return {};
    AvailableJ=Remaining;
    Tanks=Next;
    return Out;
}

// Instantaneous full-supply request upstream of the ideal converter.
// A blocked or disconnected drive requests zero. A seized motor requests
// its current-limited stall power. This preview has no side effects.
inline double PumpDemandW(const FTanks& Tanks,double MaxV,double Seconds,const PumpDriveSpec& Spec={})
{
    FTanks Copy=Tanks;
    double Budget=5000.*Seconds;
    const auto Preview=RunPumpDrive(Copy,Budget,MaxV,Seconds,Spec);
    return Preview.Valid ? Preview.VoltageV*Preview.CurrentA : 0.;
}
}
