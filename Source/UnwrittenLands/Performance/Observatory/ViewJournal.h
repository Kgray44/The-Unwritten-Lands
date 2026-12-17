#pragma once

// One render-thread writer per role. The game thread reads only published
// immutable slots. A fresh pair of journals is required for each session.
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace Unwritten::Observatory
{
enum class EViewRole : std::uint8_t { Host, Peer };

struct FViewLayout
{
    std::int32_t RasterX{}, RasterY{}, OutputX{}, OutputY{};
    float SecondaryFraction{};
    std::uint8_t PrimaryMethod{}, AA{};
    std::int32_t ViewX{}, ViewY{}, RasterLeft{}, RasterTop{}, OutputLeft{}, OutputTop{};
    std::uint8_t SecondaryMethod{};
    bool ScreenPercentage{};

    bool operator==(const FViewLayout&) const = default;
};

struct FViewSample
{
    std::uint64_t Frame{};
    FViewLayout Layout{};
    std::uint32_t ViewKey{};
    float FovDegrees{};
    bool Cut{};
};

enum class EViewStatus { Pending, Incomplete, Changed, Complete };

struct FViewReport
{
    EViewStatus Status{EViewStatus::Pending};
    FViewLayout Layout{};
    std::uint32_t Samples{}, Cuts{}, KeyChanges{};
};

class FViewJournal final
{
public:
    static constexpr std::uint32_t Capacity = 4096;
    const EViewRole Role;

    explicit FViewJournal(EViewRole InRole) : Role(InRole) {}

    void Reject() { Failed.store(true, std::memory_order_release); }

    void Append(const FViewSample& Value)
    {
        if (Writing.test_and_set(std::memory_order_acquire))
        {
            Reject();
            return;
        }
        const auto N = Published.load(std::memory_order_relaxed);
        const auto& L = Value.Layout;
        if (N == Capacity || (N && Slots[N-1].Frame >= Value.Frame) ||
            L.RasterX <= 0 || L.RasterY <= 0 || L.OutputX <= 0 || L.OutputY <= 0 ||
            !std::isfinite(L.SecondaryFraction) || L.SecondaryFraction <= 0 ||
            !std::isfinite(Value.FovDegrees) || Value.FovDegrees <= 0 || Value.FovDegrees >= 180)
        {
            Reject();
        }
        else
        {
            Slots[N] = Value;
            Published.store(N+1, std::memory_order_release);
        }
        Writing.clear(std::memory_order_release);
    }

    // Local inspection only. No view key, pose or frame ID in the aggregate.
    bool Copy(std::uint32_t Index, FViewSample& Out) const
    {
        if (Index >= Published.load(std::memory_order_acquire)) return false;
        Out = Slots[Index];
        return true;
    }

    // Nonblocking. Verify one sample every tick of [Begin, End), plus
    // progress past the last tick before returning a complete interval.
    FViewReport Read(std::uint64_t Begin, std::uint64_t End) const
    {
        FViewReport Result;
        const auto N = Published.load(std::memory_order_acquire);
        if (Failed.load(std::memory_order_acquire) || End <= Begin || End-Begin >= Capacity)
            return {EViewStatus::Incomplete};
        if (!N || Slots[N-1].Frame < End)
            return {N == Capacity ? EViewStatus::Incomplete : EViewStatus::Pending};
        std::uint64_t Next = Begin;
        std::uint32_t LastKey = 0;
        for (std::uint32_t I = 0; I < N; ++I)
        {
            const auto& V = Slots[I];
            if (V.Frame < Begin) continue;
            if (V.Frame >= End) break;
            if (V.Frame != Next++) return {EViewStatus::Incomplete};
            if (!Result.Samples) Result.Layout = V.Layout;
            if (!(V.Layout == Result.Layout)) return {EViewStatus::Changed};
            if (Result.Samples && V.ViewKey != LastKey) ++Result.KeyChanges;
            LastKey = V.ViewKey;
            if (V.Cut) ++Result.Cuts;
            ++Result.Samples;
        }
        if (Next != End) return {EViewStatus::Incomplete};
        Result.Status = EViewStatus::Complete;
        return Result;
    }

private:
    std::array<FViewSample, Capacity> Slots{};
    std::atomic_flag Writing = ATOMIC_FLAG_INIT;
    std::atomic<std::uint32_t> Published{0};
    std::atomic<bool> Failed{false};
};

struct FViewPair
{
    FViewReport Host, Peer;

    bool Complete() const
    {
        return Host.Status == EViewStatus::Complete && Peer.Status == EViewStatus::Complete &&
               Host.Samples && Host.Samples == Peer.Samples;
    }

    // Host and peer may use different window sizes. Compare each to the
    // corresponding role in the other run, never to the primary display.
    bool SameLayouts(const FViewPair& Other) const
    {
        return Complete() && Other.Complete() &&
               Host.Layout == Other.Host.Layout && Peer.Layout == Other.Peer.Layout;
    }
};

inline FViewPair ReadViews(const FViewJournal& Host, const FViewJournal& Peer,
                           std::uint64_t Begin, std::uint64_t End)
{
    if (Host.Role != EViewRole::Host || Peer.Role != EViewRole::Peer)
        return {{EViewStatus::Incomplete}, {EViewStatus::Incomplete}};
    return {Host.Read(Begin, End), Peer.Read(Begin, End)};
}
}
