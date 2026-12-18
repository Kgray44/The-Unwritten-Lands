#pragma once
#include "TileClock.h"
#include "TileLedger.h"

namespace Unwritten::Perception
{
struct FStageTotals
{
    FTileStages Sum{};
    double Peak{};
};

class FStageJournal
{
    std::array<FTileStages,Observatory::FViewJournal::Capacity> Rows{};
    std::uint64_t Base{}, LastUpdate{};
    std::uint32_t Count{}, PriorBare{}, PriorKeys{};
    bool Failed{};

public:
    bool Push(const FTileClock& Clock, std::uint64_t Tick, const FTurnover& Delta)
    {
        if (Failed) return false;
        Failed=true;
        if (!Count) Base=Tick;
        if (Count>=Rows.size() || Tick<Base || Tick-Base!=Count ||
            Delta.Resized || Delta.Bare>Delta.Keys || Delta.Keys>Meadow::MaxResident ||
            (Count && PriorKeys+Delta.Added!=Delta.Keys+Delta.Removed)) return false;
        auto& R=Rows[Count];
        if (!Clock.Sample(Tick,!Count,LastUpdate,R)) return false;
        // No predecessor for the first observation. It cannot be retained.
        if (Count && (Delta.Added!=R.Generated || Delta.Removed!=R.Removed ||
            Delta.NewPlants!=R.Plants ||
            PriorBare+(R.Generated-R.Batches)!=Delta.Bare+(R.Removed-R.Destroyed))) return false;
        ++Count;
        PriorKeys=Delta.Keys;
        PriorBare=Delta.Bare;
        Failed=false;
        return true;
    }

    std::optional<FStageTotals> Collect(std::uint64_t Start, std::uint32_t Raw,
                                        const FKeyTotals& Keys) const
    {
        constexpr auto Trim=Observatory::FViewInterval::Trim;
        if (Failed || Raw<=2*Trim || Raw>Observatory::FViewInterval::MaxRows ||
            Start>(std::numeric_limits<std::uint64_t>::max)()-Raw ||
            Start+Trim<=Base || Start+Raw-Trim-Base>=Count) return {};
        FStageTotals Out{};
        auto& S=Out.Sum;
        for (auto I=Start+Trim-Base; I<Start+Raw-Trim-Base; ++I)
        {
            const auto& R=Rows[I];
            S.Updates+=R.Updates;
            S.Update+=R.Update;
            S.Retirement+=R.Retirement;
            S.Placement+=R.Placement;
            S.Setup+=R.Setup;
            S.Registration+=R.Registration;
            S.Submission+=R.Submission;
            S.Removed+=R.Removed;
            S.Destroyed+=R.Destroyed;
            S.Generated+=R.Generated;
            S.Batches+=R.Batches;
            S.Plants+=R.Plants;
            S.Scans+=R.Scans;
            Out.Peak=(std::max)(Out.Peak,R.Update);
        }
        if (!S.Updates || Keys.Sum.Added!=S.Generated || Keys.Sum.Removed!=S.Removed ||
            Keys.Sum.NewPlants!=S.Plants) return {};
        return Out;
    }
};
}
