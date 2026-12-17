#pragma once

#include "FrameWindow.h"

namespace Unwritten::Observatory
{
// The engine samples its latest unit clocks before game tick. Consume once,
// later in that same engine tick, following one draw in the preceding tick.
// This is observation time. The producers need not have measured the same work.
class FUnitReadings
{
public:
    void Draw(std::uint64_t Id)
    {
        bMultiple = LastDraw && *LastDraw == Id;
        LastDraw = Id;
    }

    void Sample(std::uint64_t Id, double Game, double Render, double Rhi, double Gpu, bool SeparateRhi)
    {
        const bool Duplicate = LastSample && *LastSample == Id;
        LastSample = Id;
        Pending.reset();
        if (Duplicate || !Id || !LastDraw || *LastDraw != Id - 1 || bMultiple) return;
        Pending = FUnits{Seconds(Game), Seconds(Render), SeparateRhi ? Seconds(Rhi) : std::nullopt, Seconds(Gpu)};
    }

    bool Consume(std::uint64_t Id, FInterval& Interval)
    {
        if (!Pending) return false;
        const auto Values = *Pending;
        Pending.reset();
        if (LastSample != Id || Interval.GameMs || Interval.RenderMs || Interval.RhiMs || Interval.GpuMs)
            return false;
        Interval.GameMs = Values.GameMs;
        Interval.RenderMs = Values.RenderMs;
        Interval.RhiMs = Values.RhiMs;
        Interval.GpuMs = Values.GpuMs;
        return Interval.GameMs || Interval.RenderMs || Interval.RhiMs || Interval.GpuMs;
    }

private:
    struct FUnits
    {
        std::optional<double> GameMs, RenderMs, RhiMs, GpuMs;
    };

    static std::optional<double> Seconds(double Value)
    {
        // UE initializes its published counters to zero, including when unavailable.
        if (!(Value > 0. && Value <= 86400.)) return {};
        return Value * 1000.;
    }

    std::optional<std::uint64_t> LastDraw, LastSample;
    std::optional<FUnits> Pending;
    bool bMultiple = false;
};
}
