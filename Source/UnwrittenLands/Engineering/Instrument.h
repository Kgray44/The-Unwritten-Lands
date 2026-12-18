#pragma once

#include "CoreMinimal.h"
#include "Machine.h"

namespace Ingenuity
{
inline const TCHAR* WiringLabel(Wiring W)
{
    switch (W)
    {
    case Wiring::Single: return TEXT("A only");
    case Wiring::Series: return TEXT("A + B series");
    case Wiring::Parallel: return TEXT("A + B parallel");
    case Wiring::Fault: return TEXT("Breaker tripped");
    default: return TEXT("Open switch");
    }
}

inline const TCHAR* Diagnosis(const Machine& M)
{
    if (M.Parts<3) return TEXT("Fit the missing drive modules.");
    if (M.Circuit==Wiring::Fault) return TEXT("Short circuit. Change circuit to reset.");
    if (M.LowWater()) return TEXT("Float shut the gate at 700 L.");
    if (M.Motion.Braking) return TEXT("Braking. Let the drive stop before fitting parts.");
    if (M.Motion.Enabled && M.Motion.Gate.Moving(M.Gate*.25))
        return M.Aperture()<M.Gate*.25 ? TEXT("Gate opening.") : TEXT("Gate closing.");
    if (M.Motion.Enabled && M.Motion.Selector.Moving(int(M.Circuit))) return TEXT("Selector moving between contacts.");
    if (M.Meter.Motor.ValveClosed && M.Meter.Motor.CurrentA>0.) return TEXT("Pump building head against the check valve.");
    if (M.Unloaded) return TEXT("Clutch open. The shaft runs free.");
    if (M.Mode==Lift && M.Height>=M.Top) return TEXT("Ratchet holds. Close gate or charge.");
    if (M.Tanks.UpperM3<1.e-9 && !M.Wind) return TEXT("Tank empty. Pump with stored power.");
    if (M.Gate && !M.Speed && M.Meter.Water.Valid)
        return M.Mode==Lift && M.Ratio==3 ? TEXT("Stalled. Shift down or add flow.") : TEXT("Stalled. Open the gate further.");
    if (M.AC() && !M.Speed) return TEXT("AC needs a turning shaft.");
    if (M.Mode==Centrifugal && M.Meter.Motor.PressureTrip) return TEXT("Pressure limit. Pump isolated.");
    if (!M.Gate && !M.Wind && M.Cell.StoredJ<=0. && M.BatteryLoad())
        return TEXT("No charge. Open the gate.");
    if (M.Cell.StoredJ>=BatteryCapacityJ && M.Mode==Charge) return TEXT("Cell full. Surplus dissipates.");
    if (M.Gate==0 && !M.Wind && M.Speed==0. && !M.Wired() && M.Mode<Lamp)
        return TEXT("Open gate to admit water.");
    if (M.Meter.Electric.BatteryDeltaJ<0.) return TEXT("Drawing from the battery.");
    if (M.Meter.Electric.BatteryDeltaJ>0.) return TEXT("Charging the battery.");
    return M.FloatStop ? TEXT("Float armed at 700 L.") : TEXT("Finite tanks. No river intake.");
}

inline const TCHAR* ServiceLabel(const Machine& M)
{
    switch (M.Mode)
    {
    case Charge: return M.Circuit==Wiring::Off ? TEXT("Charge") : WiringLabel(M.Circuit);
    case Lamp: return TEXT("Lamp");
    case ReturnPump: return TEXT("Return pump");
    case Saw: return TEXT("Dry saw");
    case Centrifugal: return TEXT("DC pump");
    case SinglePhase: return TEXT("Single phase");
    case StarBank: return TEXT("Three phase Y");
    case DeltaBank: return TEXT("Three phase delta");
    default: return TEXT("Winch");
    }
}

enum class Provenance { Modeled, Estimated, Unavailable };
struct FQuantity
{
    int Socket;
    const TCHAR* Label;
    const TCHAR* Unit;
    TOptional<double> Value;
    Provenance Source;
};

// Immutable, local inspection. A missing module has no rows. No samples are
// inferred from the animation, a stale electrical reading or an unloaded site.
struct FInspection
{
    FGuid World, Structure, Support, FarSupport;
    // Process-local only. Re-creating a device must invalidate old commands
    // even when stable IDs and command counters coincide.
    FGuid Installation;
    uint64 Revision=0;
    FString Summary;
    unsigned ConnectedPorts=0;
    TArray<FQuantity,TInlineAllocator<32>> Rows;

    void Describe(const Machine& M,double WindMps)
    {
        Rows.Reset();
        ConnectedPorts=0;
        for (const auto& E : Links)
            if (int(Ports[E[0]-1].Owner)<=M.Parts && int(Ports[E[1]-1].Owner)<=M.Parts)
                ConnectedPorts|=(1u<<E[0])|(1u<<E[1]);
        Summary=FString::Printf(TEXT("%d/4   %s   %d:1   Gate %d%%   %s"),M.Parts,
            ServiceLabel(M),M.Ratio,FMath::RoundToInt(100.*M.Aperture()),Diagnosis(M));
        if (!M.Parts) return;
        auto Add=[&](int SocketId,const TCHAR* Name,const TCHAR* Unit,double Value,
                     Provenance Kind=Provenance::Modeled)
        {
            Rows.Add(FQuantity{SocketId,Name,Unit,Kind==Provenance::Unavailable ?
                TOptional<double>() : TOptional<double>(Value),Kind});
        };
        Add(3,TEXT("High tank"),TEXT("m³"),M.Tanks.UpperM3);
        Add(6,TEXT("Tail tank"),TEXT("m³"),M.Tanks.LowerM3);
        Add(3,TEXT("Head"),TEXT("m"),M.Tanks.HeadM());
        Add(3,TEXT("Static head equivalent"),TEXT("Pa"),WaterDetail::WeightNPerM3*M.Tanks.HeadM(),Provenance::Estimated);
        if (M.Parts<3) return;
        const auto& R=M.Meter;
        const auto Supply=R.Water.Valid ? Provenance::Modeled : Provenance::Unavailable;
        Add(4,TEXT("Gate flow"),TEXT("m³/s"),R.Water.FlowM3s,Supply);
        Add(4,TEXT("Net head"),TEXT("m"),R.Water.NetHeadM,
            R.Water.FlowM3s==0. ? Provenance::Unavailable : Provenance::Modeled);
        Add(7,TEXT("Drive torque"),TEXT("N·m"),R.DriveNm,Supply);
        Add(7,TEXT("Shaft speed"),TEXT("rad/s"),M.Speed);
        Add(7,TEXT("Drive power"),TEXT("W"),R.ShaftW,Supply);
        Add(7,TEXT("Wind at rotor"),TEXT("m/s"),WindMps,
            M.Wind && WindMps>=0. ? Provenance::Estimated : Provenance::Unavailable);
        Add(14,TEXT("Lift"),TEXT("m"),M.Height);
        Add(14,TEXT("Lift work"),TEXT("J"),M.Weight*M.Height);
        Add(7,TEXT("Shaft"),TEXT("rpm"),M.Speed*30./UE_DOUBLE_PI);
        Add(8,TEXT("Driven gear"),TEXT("rpm"),WinchTrain(M.Ratio==6).Rotation(GearShaft,M.Speed)*30./UE_DOUBLE_PI);
        Add(7,TEXT("Load engaged"),TEXT("0/1"),M.Unloaded ? 0. : 1.);
        Add(3,TEXT("Float enabled"),TEXT("0/1"),M.FloatStop ? 1. : 0.);
        if (M.Parts<4) return;
        Add(11,TEXT("Stored charge energy"),TEXT("J"),M.Cell.StoredJ);
        const auto Circuit=R.Electric.Valid ? Provenance::Modeled : Provenance::Unavailable;
        Add(12,TEXT("Load voltage"),TEXT("V"),R.Electric.VoltageV,Circuit);
        Add(12,TEXT("Load current"),TEXT("A"),R.Electric.CurrentA,Circuit);
        Add(12,TEXT("Load power"),TEXT("W"),R.Electric.LoadJ/M.Step,Circuit);
        Add(6,TEXT("Pump flow"),TEXT("m³/s"),R.Return.FlowM3s,
            R.Return.Valid ? Provenance::Modeled : Provenance::Unavailable);
        Add(12,TEXT("Cutting work"),TEXT("J"),M.Tool.WorkJ());
        Add(12,TEXT("Saw travel"),TEXT("m"),M.Tool.Distance(M.Tool.Angle));
        Add(11,TEXT("Generator"),TEXT("W"),R.Electric.GeneratedJ/M.Step,Circuit);
        Add(11,TEXT("Cell charge"),TEXT("%"),100.*M.Cell.StoredJ/BatteryCapacityJ);
        const auto Lighting=R.Alternating.Valid ? Provenance::Modeled : Circuit;
        Add(12,TEXT("Lamp A"),TEXT("W"),M.LampW(0),Lighting);
        Add(12,TEXT("Lamp B"),TEXT("W"),M.LampW(1),Lighting);
        Add(12,TEXT("Circuit trip"),TEXT("0/1"),M.Circuit==Wiring::Fault || R.Electric.Tripped ? 1. : 0.);
        if (M.AC())
        {
            Add(12,TEXT("Lamp C"),TEXT("W"),M.LampW(2),Lighting);
            Add(11,TEXT("Frequency"),TEXT("Hz"),R.Alternating.Hz,Lighting);
            Add(11,TEXT("Line RMS"),TEXT("V"),R.Alternating.LineV,Lighting);
            Add(11,TEXT("Line RMS"),TEXT("A"),R.Alternating.LineA,Lighting);
        }
        if ((M.Mode==Centrifugal || M.Mode==ReturnPump) && R.Motor.Valid)
        {
            Add(12,TEXT("Armature"),TEXT("A"),R.Motor.CurrentA);
            Add(12,TEXT("Pump speed"),TEXT("rad/s"),R.Motor.SpeedRadS);
            Add(12,TEXT("Motor torque"),TEXT("N·m"),R.Motor.TorqueNm);
            Add(6,TEXT("Pump rise"),TEXT("Pa"),R.Motor.PumpPressurePa);
        }
    }
};
}
