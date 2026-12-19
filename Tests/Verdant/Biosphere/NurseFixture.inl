#pragma once
// Test-only ForestPlan.h for f8a5b6a2 Nurse.h. No engine types are needed
// beyond a time source, cancellation and the fixture's real stone query.
namespace Verdant::Underwood
{
namespace W=Biosphere::Woodland;
using uint64=std::uint64_t;
struct FMath {static double Square(double a){return a*a;}};
struct FPlatformTime
{
    static double Seconds()
    {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
};
struct FForestPlan
{
    const InitialFloor& Surface;
    struct Abort {bool Load() const {return false;}} Cancelled{};
    bool OnStone(double x,double y,double r) const {return Surface.OnStone(x,y,r);}
};
}
#include "Biosphere/EventRights.h"
#include "Ecoregions/Community.h"
#include "Arbor/Brushwood.h"
#include "Biosphere/Recruits.h"
