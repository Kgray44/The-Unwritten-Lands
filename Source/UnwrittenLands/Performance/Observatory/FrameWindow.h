#pragma once

// Single writer and reader on the game thread. Copy the snapshot, never the
// live collector, across thread boundaries. No engine or vendor dependency.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace Unwritten::Observatory
{
enum class EClock { EngineEndFrame, CsvFrameTime, RenderedFrame };
enum class ESource { Supplied, WindowsMemory };
enum class EMarker : std::uint32_t
{
    Generation = 1, Registration = 2, Collision = 4, Streaming = 8, Meadow = 16,
    Weather = 32, Camera = 64, Menu = 128, Photograph = 256, ShadowWarning = 512
};

// Low-frequency or asynchronous observations have their own sample counts.
// A missing observation never becomes a zero. All readings are nonnegative.
enum class ECounter : std::size_t
{
    ProcessResidentBytes, ProcessCommitBytes, AvailableRamBytes, TotalRamBytes,
    LocalGpuUsedBytes, LocalGpuBudgetBytes, SharedGpuBytes, TexturePoolBytes,
    NaniteBytes, VsmPages, RenderTargetBytes, GrassTiles, PendingTiles,
    SubmittedInstances, VisibleInstances, WaterQueries, EnvironmentSamples,
    CollisionReady, GenerationMs, RegistrationMs, PhysicsMs, EnvironmentMs,
    UiMs, AnimationMs, PresentedHz, GeneratedHz, Count
};

enum class EUnit { Bytes, Count, Boolean, Milliseconds, Hertz, Unknown };

constexpr EUnit Unit(ECounter Key)
{
    switch (Key)
    {
    case ECounter::ProcessResidentBytes: case ECounter::ProcessCommitBytes:
    case ECounter::AvailableRamBytes: case ECounter::TotalRamBytes:
    case ECounter::LocalGpuUsedBytes: case ECounter::LocalGpuBudgetBytes:
    case ECounter::SharedGpuBytes: case ECounter::TexturePoolBytes:
    case ECounter::NaniteBytes: case ECounter::RenderTargetBytes: return EUnit::Bytes;
    case ECounter::GenerationMs: case ECounter::RegistrationMs:
    case ECounter::PhysicsMs: case ECounter::EnvironmentMs:
    case ECounter::UiMs: case ECounter::AnimationMs: return EUnit::Milliseconds;
    case ECounter::VsmPages: case ECounter::GrassTiles: case ECounter::PendingTiles:
    case ECounter::SubmittedInstances: case ECounter::VisibleInstances:
    case ECounter::WaterQueries: case ECounter::EnvironmentSamples: return EUnit::Count;
    case ECounter::CollisionReady: return EUnit::Boolean;
    case ECounter::PresentedHz: case ECounter::GeneratedHz: return EUnit::Hertz;
    default: return EUnit::Unknown;
    }
}

struct FSeries
{
    std::uint64_t Samples = 0, LastInterval = 0;
    double Latest = 0, Peak = 0, Mean = 0;
    double FirstMs = 0, LastMs = 0;
    ESource Source = ESource::Supplied;

    bool Valid() const { return Samples > 0; }
    std::optional<double> PeriodMs() const
    {
        if (Samples < 2) return {};
        return (LastMs - FirstMs) / static_cast<double>(Samples - 1);
    }

    std::optional<double> AgeMs(double NowMs) const
    {
        if (!Valid() || !std::isfinite(NowMs) || NowMs < LastMs) return {};
        return NowMs - LastMs;
    }

    void Add(double Value, std::uint64_t Interval, double AtMs)
    {
        if (!Valid()) FirstMs = AtMs;
        LastMs = AtMs;
        ++Samples;
        LastInterval = Interval;
        Latest = Value;
        Peak = (std::max)(Peak, Value);
        Mean += (Value - Mean) / static_cast<double>(Samples);
    }
};

struct FInterval
{
    double Milliseconds = 0;
    std::uint32_t Markers = 0;
    std::optional<double> GameMs, RenderMs, RhiMs, GpuMs;
};

struct FSummary
{
    static constexpr unsigned Version = 1;
    EClock Clock = EClock::EngineEndFrame;
    std::uint64_t Accepted = 0, Rejected = 0;
    // Session-relative monotonic time at last interval end. For stale checks
    // in a stopped or stalled session, use the session's current clock.
    double CapturedMs = 0;
    bool HasPhotograph = false;
    std::array<FSeries, static_cast<std::size_t>(ECounter::Count)> Session{};

    // The following cover only the retained window. WorstInterval is the
    // one-based interval number in the session, with first occurrence on ties.
    std::size_t Count = 0, OverBudget = 0, Over33 = 0, Over50 = 0;
    double BudgetMs = 0, ElapsedMs = 0, MeanMs = 0, MedianMs = 0;
    double P95Ms = 0, P99Ms = 0, MaximumMs = 0, MeanHz = 0, Low1PctHz = 0;
    std::uint64_t WorstInterval = 0;
    FInterval Worst;
    FSeries Game, Render, Rhi, Gpu;

    bool Valid() const { return Count > 0 && Rejected == 0; }
    bool CleanTiming() const { return Valid() && !HasPhotograph; }
    std::optional<double> RenderedHz() const
    {
        if (!CleanTiming() || Clock != EClock::RenderedFrame) return {};
        return MeanHz;
    }
};

class FFrameWindow
{
public:
    static constexpr std::size_t Capacity = 512;

    bool Start(EClock Source, double TargetMs)
    {
        if (bActive || !ValidTime(TargetMs) ||
            (Source != EClock::EngineEndFrame && Source != EClock::CsvFrameTime &&
             Source != EClock::RenderedFrame)) return false;
        State = {};
        State.Clock = Source;
        State.BudgetMs = TargetMs;
        bActive = true;
        return true;
    }

    void Stop() { bActive = false; }
    bool Active() const { return bActive; }

    // Attach a sparse reading to the most recently completed interval.
    bool Observe(ECounter Key, double Value, ESource Source = ESource::Supplied)
    {
        if (!bActive || !State.Count) return false;
        const auto Index = static_cast<std::size_t>(Key);
        const auto Units = Unit(Key);
        if (Units == EUnit::Unknown || !std::isfinite(Value) || Value < 0 ||
            (Units == EUnit::Boolean && Value != 0 && Value != 1) ||
            ((Units == EUnit::Bytes || Units == EUnit::Count) && std::trunc(Value) != Value) ||
            (Source != ESource::Supplied && Source != ESource::WindowsMemory) ||
            (Source == ESource::WindowsMemory && Key > ECounter::TotalRamBytes) ||
            (State.Session[Index].Valid() && State.Session[Index].Source != Source))
        {
            ++State.Rejected;
            return false;
        }
        State.Session[Index].Source = Source;
        State.Session[Index].Add(Value, State.Accepted, State.CapturedMs);
        return true;
    }

    bool Push(const FInterval& Frame)
    {
        if (!bActive) return false;
        if (Frame.Markers & static_cast<std::uint32_t>(EMarker::Photograph)) State.HasPhotograph = true;
        if (!ValidTime(Frame.Milliseconds) || Frame.Markers >= 1024 ||
            !ValidScope(Frame.GameMs) || !ValidScope(Frame.RenderMs) ||
            !ValidScope(Frame.RhiMs) || !ValidScope(Frame.GpuMs))
        {
            ++State.Rejected;
            return false;
        }
        History[State.Accepted % Capacity] = Frame;
        ++State.Accepted;
        State.CapturedMs += Frame.Milliseconds;
        if (State.Count < Capacity) ++State.Count;
        return true;
    }

    // Oldest retained frame first. Borrowed until the next Push or Start.
    const FInterval* At(std::size_t Index) const
    {
        if (Index >= State.Count) return nullptr;
        return &History[(State.Accepted - State.Count + Index) % Capacity];
    }

    // Call at instrument cadence, never per paint. Matches FrameAudit.summary
    // and its rounded-up slow tail. Scopes may overlap and are never summed.
    FSummary Snapshot() const
    {
        FSummary Result = State;
        const auto N = State.Count;
        if (!N) return Result;

        std::array<double, Capacity> Times;
        for (std::size_t I = 0; I < N; ++I)
            Result.ElapsedMs += At(I)->Milliseconds;
        double EndMs = State.CapturedMs - Result.ElapsedMs;
        for (std::size_t I = 0; I < N; ++I)
        {
            const auto& Frame = *At(I);
            const auto Id = State.Accepted - N + I + 1;
            const double Ms = Frame.Milliseconds;
            Times[I] = Ms;
            EndMs += Ms;
            Result.OverBudget += Ms > Result.BudgetMs;
            Result.Over33 += Ms > 33.3;
            Result.Over50 += Ms > 50;
            if (Ms > Result.MaximumMs)
            {
                Result.MaximumMs = Ms;
                Result.WorstInterval = Id;
                Result.Worst = Frame;
            }
            if (Frame.GameMs) Result.Game.Add(*Frame.GameMs, Id, EndMs);
            if (Frame.RenderMs) Result.Render.Add(*Frame.RenderMs, Id, EndMs);
            if (Frame.RhiMs) Result.Rhi.Add(*Frame.RhiMs, Id, EndMs);
            if (Frame.GpuMs) Result.Gpu.Add(*Frame.GpuMs, Id, EndMs);
        }
        std::sort(Times.begin(), Times.begin() + N);
        Result.MeanMs = Result.ElapsedMs / static_cast<double>(N);
        Result.MeanHz = 1000.0 / Result.MeanMs;
        Result.MedianMs = (Times[(N - 1) / 2] + Times[N / 2]) * .5;
        Result.P95Ms = Times[(95 * N - 1) / 100];
        Result.P99Ms = Times[(99 * N - 1) / 100];
        const auto Tail = (N + 99) / 100;
        double Sum = 0;
        for (std::size_t I = N - Tail; I < N; ++I) Sum += Times[I];
        Result.Low1PctHz = 1000.0 * static_cast<double>(Tail) / Sum;
        return Result;
    }

private:
    // One nanosecond to one day. Reject corrupt data before Hz conversion.
    static bool ValidTime(double Ms) { return Ms >= .000001 && Ms <= 86400000.; }
    static bool ValidScope(std::optional<double> Ms)
    {
        return !Ms || (*Ms >= 0 && *Ms <= 86400000.);
    }

    bool bActive = false;
    FSummary State;
    std::array<FInterval, Capacity> History;
};
}
