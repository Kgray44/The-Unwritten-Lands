#pragma once

#include "CoreMinimal.h"
#include "Machine.h"

namespace Ingenuity
{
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
    TArray<FQuantity,TInlineAllocator<20>> Rows;

    void Describe(const Machine& M,double WindMps)
    {
        Rows.Reset();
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
    }
};
}
