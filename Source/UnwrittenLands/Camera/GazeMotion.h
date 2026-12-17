#pragma once

#include <algorithm>
#include <cmath>

namespace FreeGaze
{
inline double Alpha(double Rate, double Dt)
{
    return Rate > 0. && std::isfinite(Dt) ? -std::expm1(-Rate * std::max(0., Dt)) : 1.;
}

// Only soften the downward travel of the boom, never optical pitch.
// Keep an unobstructed shoulder out of the grass at the walker's feet.
// Actual slopes and obstacles are still handled by the camera sweep.
inline double ArmPitch(double Aim, double DropRoom, double Distance)
{
    if (Aim <= 0. || !(Distance > 0.)) return Aim;
    constexpr double Degrees = 57.29577951308232;
    const double Limit = Degrees*std::asin(std::clamp(DropRoom/Distance,.01,1.));
    const double Range = .35*Limit;
    const double Knee = Limit-Range;
    return Aim<=Knee ? Aim : Knee+Range*std::tanh((Aim-Knee)/Range);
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

// A single phase is shared by both directions. Reversal walks back along
// the same curve from the current value even when neither endpoint was reached.
struct FBlend
{
    double Phase = 0.;

    double Advance(bool In, double Dt, double Duration, bool Snap)
    {
        if (Snap || !(Duration>0.) || !std::isfinite(Duration) || !std::isfinite(Dt) || Dt>.5)
            Phase = In ? 1. : 0.;
        else if (Dt>0.)
            Phase = std::clamp(Phase + (In ? Dt : -Dt)/Duration, 0., 1.);
        if (Phase < 1.e-6) Phase = 0.;
        if (Phase > 1.-1.e-6) Phase = 1.;
        return Phase*Phase*(3.-2.*Phase);
    }
};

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
