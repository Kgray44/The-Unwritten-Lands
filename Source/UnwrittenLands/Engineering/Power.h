#pragma once

#include <algorithm>
#include <cmath>

namespace Ingenuity
{
// One regulated generator and buffer feed one switched, current-limited branch.
// All ratings describe the fixture. No AC, cell chemistry or inrush model.
enum class DCLoad { Off, Lamp, Motor, ShortCircuit };
inline constexpr double BatteryCapacityJ = 1200.;

struct Battery
{
    double StoredJ = 0.;
};

struct DCSpec
{
    double BusV = 24.;
    double WireOhm = .2; // both legs
    double LimitA = 6.;
    double GeneratorW = 150.; // DC output
    double GeneratorEfficiency = .85;
    double BufferW = 120.; // either direction on the bus
    double ChargeEfficiency = .9;
    double DischargeEfficiency = .9;
    double LampW = 40.;
    double MotorW = 100.;
    double MotorEfficiency = .8;

    bool IsValid() const
    {
        auto Efficiency = [](double E) { return E >= 1.e-6 && E <= 1.; };
        auto Rating = [](double W) { return W >= 0. && W <= 5000.; };
        return BusV >= 6. && BusV <= 48. && WireOhm >= 0. && WireOhm <= 1. &&
            LimitA >= 0. && LimitA <= 100. && Rating(GeneratorW) && Rating(BufferW) &&
            Rating(LampW) && Rating(MotorW) &&
            4. * WireOhm * std::max(LampW, MotorW) <= BusV * BusV &&
            Efficiency(GeneratorEfficiency) && Efficiency(ChargeEfficiency) &&
            Efficiency(DischargeEfficiency) && Efficiency(MotorEfficiency);
    }
};

struct PowerStep
{
    bool Valid = false;
    bool Tripped = false;
    double InputJ = 0., GeneratedJ = 0.;
    double VoltageV = 0., CurrentA = 0.; // switched load terminals
    double LoadJ = 0., LampJ = 0., MotorJ = 0.;
    double WireHeatJ = 0., DumpJ = 0., HeatJ = 0., BatteryDeltaJ = 0.;
};

// The caller debits ShaftJ once. A brake dissipates generator overload. A
// regulator dumps excess DC once charge rate or capacity is reached. Off
// opens only the load switch. LampJ counts delivered electrical service,
// MotorJ counts output shaft work. Invalid steps consume nothing.
inline PowerStep RunDC(Battery& Cell, double ShaftJ, DCLoad Load, double Dt,
                       const DCSpec& Spec = {})
{
    if (!(Dt >= 1.e-6 && Dt <= 1. && ShaftJ >= 0. && ShaftJ <= 10000. * Dt &&
          Cell.StoredJ >= 0. && Cell.StoredJ <= BatteryCapacityJ) || !Spec.IsValid())
        return {};

    double TargetW = 0.;
    switch (Load)
    {
        case DCLoad::Off: break;
        case DCLoad::Lamp: TargetW = Spec.LampW; break;
        case DCLoad::Motor: TargetW = Spec.MotorW; break;
        case DCLoad::ShortCircuit: break; // protective disconnect before delivery
        default: return {};
    }

    PowerStep Out;
    Out.Valid = true;
    Out.Tripped = Load == DCLoad::ShortCircuit;
    Out.InputJ = ShaftJ;
    Out.GeneratedJ = std::min(ShaftJ * Spec.GeneratorEfficiency, Spec.GeneratorW * Dt);

    // Solve P = (V - IR) I on the high-voltage branch. This form also
    // handles a lossless line. Reduce current continuously on short supply.
    const double Root = std::sqrt(std::max(0., Spec.BusV * Spec.BusV - 4. * Spec.WireOhm * TargetW));
    const double TargetA = std::min(Spec.LimitA, 2. * TargetW / (Spec.BusV + Root));
    const double DemandJ = TargetA * Spec.BusV * Dt;
    const double SurplusJ = std::max(0., Out.GeneratedJ - DemandJ);
    const double DeficitJ = std::max(0., DemandJ - Out.GeneratedJ);
    const double ChargeJ = std::min({SurplusJ, Spec.BufferW * Dt,
        (BatteryCapacityJ - Cell.StoredJ) / Spec.ChargeEfficiency});
    const double DischargeJ = std::min({DeficitJ, Spec.BufferW * Dt, Cell.StoredJ * Spec.DischargeEfficiency});
    const double AddedJ = ChargeJ * Spec.ChargeEfficiency;
    const double RemovedJ = std::min(Cell.StoredJ, DischargeJ / Spec.DischargeEfficiency);
    const double NextJ = std::min(BatteryCapacityJ, Cell.StoredJ + AddedJ - RemovedJ);
    Out.BatteryDeltaJ = NextJ - Cell.StoredJ;
    Out.DumpJ = SurplusJ - ChargeJ;

    const double BranchJ = std::min(DemandJ, Out.GeneratedJ + DischargeJ);
    Out.CurrentA = BranchJ / (Spec.BusV * Dt);
    Out.VoltageV = Out.CurrentA > 0. ? Spec.BusV - Out.CurrentA * Spec.WireOhm : 0.;
    Out.LoadJ = Out.CurrentA * Out.VoltageV * Dt;
    Out.WireHeatJ = Out.CurrentA * Out.CurrentA * Spec.WireOhm * Dt;
    if (Load == DCLoad::Lamp) Out.LampJ = Out.LoadJ;
    if (Load == DCLoad::Motor) Out.MotorJ = Out.LoadJ * Spec.MotorEfficiency;

    const double BufferHeatJ = (ChargeJ - AddedJ) + (RemovedJ - DischargeJ);
    const double GeneratorHeatJ = ShaftJ - Out.GeneratedJ;
    const double MotorHeatJ = Out.LoadJ - Out.LampJ - Out.MotorJ;
    Out.HeatJ = GeneratorHeatJ + Out.DumpJ + BufferHeatJ + Out.WireHeatJ + MotorHeatJ;
    Cell.StoredJ = NextJ;
    return Out;
}

// Ideal yaw, constant power coefficient and a governed shaft. Use the
// magnitude of the authoritative local wind sample, with validity tracked
// by the caller. Invalid speeds, no wind and safety cut-out supply no work.
inline double WindPowerW(double SpeedMps)
{
    if (!(SpeedMps >= 2. && SpeedMps < 25.)) return 0.;
    constexpr double AirKgM3 = 1.225, AreaM2 = 1., Cp = .32;
    return std::min(180., .5 * AirKgM3 * AreaM2 * Cp * SpeedMps * SpeedMps * SpeedMps);
}
}
