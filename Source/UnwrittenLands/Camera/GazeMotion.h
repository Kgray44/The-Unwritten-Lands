#pragma once

#include <algorithm>
#include <cmath>

namespace FreeGaze
{
inline double Alpha(double Rate, double Dt)
{
    return Rate > 0. && std::isfinite(Dt) ? -std::expm1(-Rate * std::max(0., Dt)) : 1.;
}

// Integrate x' = rate * (target - x) over a linearly travelling target.
// Store x - target to keep precision far from the origin. At constant speed
// this converges to -speed / rate, independent of the sampling interval.
inline double Lag(double Offset, double Travel, double Rate, double Dt, double Limit)
{
    if (!(Rate > 0.) || !(Dt > 0.) || Dt > .5 || !std::isfinite(Offset + Travel)) return 0.;
    const double A = Alpha(Rate, Dt);
    return std::clamp(Offset * (1.-A) - Travel * (A / (Rate * Dt)), -Limit, Limit);
}

struct FClearance
{
    double Length = 0.;
    double Hold = 0.;
    bool Limited = false;

    // Safe is measured along THIS frame's ray. Never interpolate positions
    // through a corner or delay an inward correction. Repeated hits on a
    // receding surface must still allow extension after the short hold.
    double Solve(double Desired, double Safe, double Dt, double Rate, bool Reset)
    {
        const double Allowed = std::clamp(Safe, 0., Desired);
        const bool Blocked = Allowed < Desired;
        if (Reset || Rate <= 0.)
        {
            Length = Allowed;
            Hold = 0.;
            Limited = Blocked;
        }
        else if (Blocked && (!Limited || Allowed < Length))
        {
            if (!Limited || Length-Allowed > .5) Hold = .055;
            Length = Allowed;
            Limited = true;
        }
        else if (Limited)
        {
            const double Step = std::max(0., Dt-Hold);
            Hold = std::max(0., Hold-Dt);
            Length = std::min(Length + (Allowed-Length)*Alpha(Rate, Step), Allowed);
            if (!Blocked && Desired-Length < .1)
            {
                Length = Desired;
                Limited = false;
            }
        }
        else Length = Desired;
        return Length;
    }
};
}
