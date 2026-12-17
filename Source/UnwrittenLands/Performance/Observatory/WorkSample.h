#pragma once

#include <cmath>
#include <cstdint>

namespace Unwritten::Observatory
{
// No global thread ticker, worker, extra per-frame log, or retained row array.
// A zero CPU delta is a valid observation with coarse scheduling counters.
struct FWorkStamp
{
    std::uint64_t User{}, Kernel{};
    double Seconds{};
    std::uint32_t Thread{};
};

struct FWorkDelta
{
    std::int32_t User{}, Kernel{}, WallUs{};
};

class FWorkClock
{
    FWorkStamp Last{};
    bool Started{}, Failed{};

public:
    bool Record(FWorkStamp Current, FWorkDelta& Delta)
    {
        Delta={};
        if (Failed) return false;
        Failed=true;
        if (!Current.Thread || !std::isfinite(Current.Seconds)) return false;
        if (Started)
        {
            if (Last.Thread!=Current.Thread || Current.User<Last.User || Current.Kernel<Last.Kernel)
                return false;
            const auto User=Current.User-Last.User, Kernel=Current.Kernel-Last.Kernel;
            const double Wall=(Current.Seconds-Last.Seconds)*1.e6;
            if (Wall<1. || Wall>60.e6 || User>600000000 || Kernel>600000000) return false;
            Delta={std::int32_t(User),std::int32_t(Kernel),std::int32_t(Wall+.5)};
        }
        Last=Current;
        Started=true;
        Failed=false;
        return true;
    }
};

// One GT counter per paired process. The null target is the disabled state.
// The same module owns the capture and the wardrobe call site.
struct FClothWindow
{
    static inline FClothWindow* Active=nullptr;
    std::int32_t Moves{}, Steps{}, NoStep{}, Displays{};
    bool Invalid{};

    // A posed tunic can cause a display between solves. Count actual method
    // entries instead of inferring them from step count or visibility.
    static void Displayed()
    {
        if (!Active) return;
        if (Active->Displays>=4096) Active->Invalid=true;
        else ++Active->Displays;
    }

    static void Add(std::int32_t Count)
    {
        auto* W=Active;
        if (!W) return;
        if (Count<0 || Count>10 || W->Moves>=4096)
        {
            W->Invalid=true;
            return;
        }
        ++W->Moves;
        W->Steps+=Count;
        if (!Count) ++W->NoStep;
    }
};
}
