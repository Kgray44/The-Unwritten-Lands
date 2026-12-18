#pragma once

#include "Power.h"

namespace Ingenuity
{
// Permanent selector positions. The fault position bridges the two rails.
enum class Wiring { Off=0, Single=1, Series=2, Parallel=3, Fault=4 };

struct LampMeter
{
    double VoltageV=0., CurrentA=0., LampJ=0.;
};

struct DistributionStep
{
    PowerStep Electric; // combined load terminals, after the shared two-leg wire
    LampMeter A, B;
    double SourceV=0.; // applied to wire + load, downstream of the breaker
    double EquivalentOhm=0.; // lamps only, meaningful when Connected
    bool Connected=false;
};

// Fixed resistances, default 40 W each at 24 V. An ideal regulator reduces
// voltage on short supply. Protection disconnects before delivery if the
// selected network would exceed the current rating at full voltage. The
// faulty position stays isolated until rewired. No inrush or thermal model.
inline DistributionStep Distribute(Battery& Cell,double ShaftJ,Wiring Layout,double Dt,
                                    const DCSpec& Spec={},double OhmA=14.4,double OhmB=14.4)
{
    if (!Spec.IsValid() || !(OhmA>=.01 && OhmA<=1.e6 && OhmB>=.01 && OhmB<=1.e6)) return {};

    double LoadOhm=0.;
    switch (Layout)
    {
        case Wiring::Off: case Wiring::Fault: break;
        case Wiring::Single: LoadOhm=OhmA; break;
        case Wiring::Series: LoadOhm=OhmA+OhmB; break;
        case Wiring::Parallel: LoadOhm=OhmA*OhmB/(OhmA+OhmB); break;
        default: return {};
    }
    const double TotalOhm=Spec.WireOhm+LoadOhm;
    DistributionStep Out;
    if (Layout==Wiring::Off || Layout==Wiring::Fault || Spec.BusV/TotalOhm>Spec.LimitA)
    {
        // The generator can still charge the cell with the breaker open.
        const auto Load=Layout==Wiring::Off ? DCLoad::Off : DCLoad::ShortCircuit;
        Out.Electric=RunDC(Cell,ShaftJ,Load,Dt,Spec);
        return Out;
    }

    // Request the entire branch's nominal W through the existing generator
    // and battery policy exactly once. Resolve the wire loss here, since the
    // reduced voltage under power limitation also changes the lamp currents.
    DCSpec Source=Spec;
    Source.WireOhm=0.;
    Source.LampW=Spec.BusV*Spec.BusV/TotalOhm;
    auto& E=Out.Electric;
    E=RunDC(Cell,ShaftJ,DCLoad::Lamp,Dt,Source);
    if (!E.Valid) return {};

    Out.Connected=true;
    Out.EquivalentOhm=LoadOhm;
    E.CurrentA=std::sqrt(E.LoadJ/(TotalOhm*Dt));
    Out.SourceV=E.CurrentA*TotalOhm;
    E.VoltageV=E.CurrentA*LoadOhm;
    E.WireHeatJ=E.CurrentA*E.CurrentA*Spec.WireOhm*Dt;
    E.HeatJ+=E.WireHeatJ;
    auto LampAt=[Dt](double Amps,double Resistance)
    {
        const double Volts=Amps*Resistance;
        return LampMeter{Volts,Amps,Amps*Volts*Dt};
    };
    const bool Split=Layout==Wiring::Parallel;
    Out.A=LampAt(Split ? E.VoltageV/OhmA : E.CurrentA,OhmA);
    if (Layout!=Wiring::Single)
        Out.B=LampAt(Split ? E.VoltageV/OhmB : E.CurrentA,OhmB);
    E.LoadJ=E.LampJ=Out.A.LampJ+Out.B.LampJ;
    return Out;
}
}
