#pragma once

namespace Wilds
{
// Seconds on the same world clock as Wilds. No tick or second timer.
struct StagWindow
{
    static constexpr double AcquireCm=4800.,BiasCm=600.,PrefetchCm=6400.;
    static constexpr double HoldSeconds=4.;
    double LastNear=0.;
    void Touch(double time) {LastNear=time;}
    bool Expired(double time) const {return time<LastNear || time-LastNear>=HoldSeconds;}
};
}
