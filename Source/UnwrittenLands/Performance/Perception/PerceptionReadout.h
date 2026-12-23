#pragma once
#include "MeadowTrace.h"

namespace Unwritten::Perception
{
// A single game-thread call. The HUD must consume the result immediately.
// Never expose a cached overlay during photography or across a skipped tick.
enum class EReadout : std::uint8_t { Off, Collect, Graph };

struct FPerceptionReading
{
    FSnapshot Sample{};
    std::uint64_t Plants{};
    bool OnGraph{};

    bool Current(std::uint64_t Frame, std::uint32_t Key, bool Clean) const
    {
        return !Clean && Sample.MayDisplay(OnGraph) && Sample.Reference &&
               Sample.SampleFrame==Frame && Sample.Reference->Frame==Frame &&
               Sample.Reference->ViewKey==Key;
    }
};

struct FReadoutTotals
{
    std::uint64_t Samples{}, Drawn{}, Components{}, Potential{}, Outside{}, Unknown{}, Plants{};
    double ScanUs{}, WorstUs{}, TextUs{};
};

class FPerceptionReadout
{
    FReadoutTotals Totals{};
    EReadout Mode{};
    std::uint64_t Last{}, Painted{};
    std::uint32_t Key{};
    bool Graph{};

public:
    void Start(EReadout Selection)
    {
        *this={};
        Mode=Selection;
    }

    FReadoutTotals Stop()
    {
        const auto Out=Totals;
        Start(EReadout::Off);
        return Out;
    }

    bool CanSample(std::uint64_t Frame, bool Clean) const
    {
        return (Mode==EReadout::Collect || Mode==EReadout::Graph) && Frame>Last && !Clean;
    }

    // The caller derives both values from the reference Canvas view. Raster
    // and GPU visibility stay unavailable. No read of an earlier O00 interval.
    FPerceptionReading Record(const Observatory::FViewSample& View, const FMeadowRow& Row,
                              std::uint64_t Frame, bool Clean)
    {
        Graph=false;
        if (!CanSample(Frame,Clean) || Frame!=View.Frame || !View.ViewKey || View.Cut ||
            View.Layout.OutputX<=0 || View.Layout.OutputY<=0 ||
            !(View.FovDegrees>0.f && View.FovDegrees<180.f)) return {};
        const auto S=Row.Snapshot(View,Clean);
        if (!S.Complete || S.Considered>FMeadowTrace::ComponentLimit ||
            Row.Instances<S.Considered || (!S.Considered && Row.Instances) ||
            Row.Instances>S.Considered*std::uint64_t(2147483647) ||
            Totals.Plants>(std::numeric_limits<std::uint64_t>::max)()-Row.Instances ||
            !std::isfinite(Totals.ScanUs+Row.Microseconds)) return {};
        ++Totals.Samples;
        Totals.Components+=S.Considered;
        Totals.Potential+=S.Potential;
        Totals.Outside+=S.Outside;
        Totals.Unknown+=S.Unknown;
        Totals.Plants+=Row.Instances;
        Totals.ScanUs+=Row.Microseconds;
        Totals.WorstUs=(std::max)(Totals.WorstUs,Row.Microseconds);
        Last=Frame;
        Key=View.ViewKey;
        Graph=Mode==EReadout::Graph;
        return {S,Row.Instances,Graph};
    }

    bool Drawn(std::uint64_t Frame, std::uint32_t ViewKey, double TextUs)
    {
        if (!Graph || Frame!=Last || Painted==Frame || Key!=ViewKey ||
            !(TextUs>=0.) || !std::isfinite(Totals.TextUs+TextUs)) return false;
        ++Totals.Drawn;
        Totals.TextUs+=TextUs;
        Painted=Frame;
        return true;
    }
};
}
