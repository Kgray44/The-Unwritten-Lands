#pragma once

#include "../Meadow/TileBudget.h"
#include <cmath>
#include <cstdint>

namespace Unwritten::Perception
{
// One optional local cosmetic addition between two ordinary island ticks.
// Only a stock scan may grant the next key. No new search, actor pointers,
// partial batches, timers, or debt to carry across an interruption.
class FCutWindow
{
    std::uint64_t Frame{}, LastFrame{};
    double ScanTime{}, LastWall{};
    std::int32_t X{}, Y{};
    int Expected{};
    bool Recovering{}, Armed{};

public:
    void Cancel() { Recovering=Armed=false; }

    void Plan(std::uint64_t Tick, double Now, bool Cut, bool Stationary, int Resident,
              int Backlog, std::int32_t FirstX, std::int32_t FirstY)
    {
        Armed=false;
        if ((!Cut && (!Recovering || !Stationary)) || !std::isfinite(Now) || Now<0. ||
            Resident<0 || Resident>=Meadow::MaxResident || Backlog<=0 ||
            Backlog>Meadow::MaxResident-Resident || (Recovering && (Tick<=Frame || Now<=ScanTime)))
            return Cancel();
        Frame=Tick;
        ScanTime=Now;
        LastWall=0.;
        X=FirstX;
        Y=FirstY;
        Expected=Resident;
        Recovering=Armed=true;
    }

    bool Pending() const { return Armed; }

    // Wall time between consecutive post-camera callbacks includes the
    // current frame up to this point. Do not use fixed simulation delta as
    // evidence of spare time. Missing or slow intervals forfeit this slot.
    // This cannot certify GPU, memory or end-of-frame headroom.
    bool Room(std::uint64_t Tick, double Wall)
    {
        const double Gap=Wall-LastWall;
        const bool Ok=LastWall>0. && LastFrame<Tick && Tick-LastFrame==1 &&
                      Gap>0. && Gap+Meadow::TimeUs*1.e-6<=1./60.;
        LastWall=std::isfinite(Wall) && Wall>0. ? Wall : 0.;
        LastFrame=Tick;
        return Ok;
    }

    // The caller must check the current view, world, population and generation.
    template<class TAdd>
    bool Try(std::uint64_t Tick, double Now, bool Eligible, int Resident, bool HasRoom, TAdd Add)
    {
        if (!Armed) return false;
        const double Age=Now-ScanTime;
        if (!Eligible || Resident!=Expected || Tick<Frame || !std::isfinite(Age) || Age<0. || Age>=.1)
        {
            Cancel();
            return false;
        }
        if (Tick==Frame || Age<.05-1.e-5) return false;
        Armed=false;
        if (!HasRoom) return false;
        const double Elapsed=Add(X,Y);
        // A synchronous call can overrun. Never grant a second extra
        // slice on this cut after an overrun or failed revalidation.
        if (!std::isfinite(Elapsed) || Elapsed<0. || Elapsed>Meadow::TimeUs) Cancel();
        return std::isfinite(Elapsed) && Elapsed>=0.;
    }
};
}
