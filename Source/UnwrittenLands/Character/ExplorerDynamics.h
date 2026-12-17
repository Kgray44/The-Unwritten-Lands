#pragma once

#include <algorithm>
#include <cmath>

namespace ExplorerDynamics
{
// Exact constant-exposure solution to dW/dt = kR(1-W) - dW.
// Expm1 also retains precision for short substeps. No clock is advanced here.
inline double Wetness(double Initial, double Rain, double Seconds, double Uptake, double Drying)
{
    const double Wet = std::isfinite(Initial) ? std::clamp(Initial, 0., 1.) : 0.;
    if (!(Seconds > 0.) || !std::isfinite(Seconds) || !std::isfinite(Rain) ||
        !std::isfinite(Uptake) || !std::isfinite(Drying)) return Wet;
    const double Supply = std::clamp(Rain, 0., 1.) * std::clamp(Uptake, 0., 10.);
    const double Rate = Supply + std::clamp(Drying, 0., 10.);
    if (Rate <= 0.) return Wet;
    return std::clamp(Wet + (Supply/Rate - Wet) * -std::expm1(-Rate * Seconds), 0., 1.);
}

// Only a lifted foot can touch down. Ignore stale poses and large changes of
// support, e.g. teleport, a skipped update or a step over a ledge.
struct FFootPlant
{
    bool Lifted = false;

    bool Update(double ClearanceCm, bool Supported, double Delta)
    {
        if (!Supported || !std::isfinite(ClearanceCm) || ClearanceCm < -6. ||
            !(Delta > 0. && Delta <= .1))
        {
            Lifted = false;
            return false;
        }
        if (ClearanceCm >= 13.) Lifted = true;
        if (!Lifted || ClearanceCm > 7.) return false;
        Lifted = false;
        return true;
    }
};

// Cap cadence rather than scaling the whole animation graph to sprint speed.
// Airborne, slow locomotion and idles retain their authored timing.
inline double Cadence(double Speed, double JogSpeed, double Limit, bool Grounded)
{
    if (!Grounded || !(JogSpeed > 0.) || !std::isfinite(Speed) || !std::isfinite(Limit)) return 1.;
    return std::clamp(Speed/JogSpeed, 1., std::clamp(Limit, 1., 1.35));
}
}
