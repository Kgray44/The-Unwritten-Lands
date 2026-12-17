#pragma once
#include <algorithm>
#include <cmath>

namespace Coast
{
// Every temporal coefficient in WaterContact is a multiple of .01.
// Wrapping after 100 cycles preserves all harmonics, including 1.61.
struct WakePhase
{
    static constexpr double Period=628.31853071795864769;
    double Angle=0.;

    void Advance(double seconds,double slip)
    {
        if (!(seconds>0.) || !std::isfinite(seconds) || !std::isfinite(slip)) return;
        const double rate=1.7+std::clamp(slip,0.,4.)*2.1;
        Angle+=std::min(seconds,.25)*rate;
        if (Angle>=Period) Angle-=Period;
    }
};
}
