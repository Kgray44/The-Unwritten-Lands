#pragma once
#include "ViewJournal.h"

namespace Unwritten::Observatory
{
struct FCameraRange
{
    float MinFov{}, MaxFov{};
    std::uint32_t UnknownKeys{};
};

struct FPairedRaster
{
    FViewPair Pair{};
    FCameraRange Host{}, Peer{};
    std::uint32_t RawFrames{};
};

// Mirrors the UE 5.9 GT callbacks for a single explicit CsvProfile START /
// STOP. Do not derive CSV indices from log prefixes or render frame numbers.
class FViewInterval final
{
    enum class EPhase { Empty, Running, StopRequested, Catchup, Waiting, Readable, Rejected };
    EPhase Phase = EPhase::Empty;
    std::uint64_t Base{};
    std::uint32_t Rows{};

    bool Matches(std::uint64_t Tick, std::int32_t Index) const
    {
        return Index >= 0 && std::uint32_t(Index) == Rows && Tick >= Base && Tick-Base == Rows;
    }

    bool Reject()
    {
        Phase = EPhase::Rejected;
        return false;
    }

    static bool Describe(const FViewJournal& Source, std::uint64_t First, std::uint64_t Limit,
                         FCameraRange& Out)
    {
        FViewSample Sample;
        auto Next = First;
        Out = {180.f, 0.f, 0};
        for (std::uint32_t I=0; I<FViewJournal::Capacity && Source.Copy(I, Sample); ++I)
        {
            if (Sample.Frame < First) continue;
            if (Sample.Frame >= Limit) return Next == Limit;
            if (Sample.Frame != Next++) return false;
            if (!Sample.ViewKey) ++Out.UnknownKeys;
            if (Sample.FovDegrees < Out.MinFov) Out.MinFov = Sample.FovDegrees;
            if (Sample.FovDegrees > Out.MaxFov) Out.MaxFov = Sample.FovDegrees;
        }
        return false;
    }

public:
    // Identical to the default O10 paired route. Leave enough room for
    // the trailing view and CSV catch-up callbacks. No buffer rollover.
    static constexpr std::uint32_t Trim = 5;
    static constexpr std::uint32_t MaxRows = FViewJournal::Capacity-2;

    bool Begin(std::uint64_t Tick, std::int32_t Index)
    {
        if (Phase != EPhase::Empty || Index != 0) return Reject();
        Base = Tick;
        Phase = EPhase::Running;
        return true;
    }

    bool StopRequested(std::uint64_t Tick, std::int32_t Index)
    {
        if (Phase != EPhase::Running || !Matches(Tick, Index) ||
            Rows < 2*Trim || Rows >= MaxRows) return Reject();
        Phase = EPhase::StopRequested;
        return true;
    }

    bool EndFrame(std::uint64_t Tick, std::int32_t Index)
    {
        if (!Matches(Tick, Index)) return Reject();
        if (Phase == EPhase::Catchup)
        {
            // Last callback for the writer, outside the requested rows.
            Phase = EPhase::Waiting;
            return true;
        }
        if ((Phase != EPhase::Running && Phase != EPhase::StopRequested) || Rows >= MaxRows)
            return Reject();
        ++Rows;
        if (Phase == EPhase::StopRequested) Phase = EPhase::Catchup;
        return true;
    }

    bool Finish(std::uint64_t Tick, std::int32_t Count)
    {
        if (Phase != EPhase::Waiting || Count <= 0 || !Matches(Tick, Count-1)) return Reject();
        Phase = EPhase::Readable;
        return true;
    }

    EViewStatus Inspect(const FViewJournal& Host, const FViewJournal& Peer, FPairedRaster& Result) const
    {
        Result = {};
        if (Phase != EPhase::Readable) return EViewStatus::Incomplete;
        const auto First = Base+Trim;
        const auto Limit = Base+Rows-Trim;
        const auto Pair = ReadViews(Host, Peer, First, Limit);
        for (const auto Status : {Pair.Host.Status, Pair.Peer.Status})
            if (Status == EViewStatus::Incomplete || Status == EViewStatus::Changed) return Status;
        if (!Pair.Complete()) return EViewStatus::Pending;
        FPairedRaster Out{Pair, {}, {}, Rows};
        if (Pair.Host.Samples != Rows-2*Trim ||
            !Describe(Host, First, Limit, Out.Host) || !Describe(Peer, First, Limit, Out.Peer))
            return EViewStatus::Incomplete;
        Result = Out;
        return EViewStatus::Complete;
    }
};
}
