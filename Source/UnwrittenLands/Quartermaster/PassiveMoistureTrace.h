#pragma once
#include "MaterialMoisture.h"
#include <array>
#include <optional>

// Read-only plot of one completed passive game-state interval. This
// cannot establish a pickup origin, measured density, current stock,
// physical moisture, or an energy debit. The existing owner alone admits
// and commits the underlying state; no private provenance is imported.
namespace Quartermaster::PassiveMoisture
{
struct Point
{
    std::uint64_t Second=0;
    std::int64_t Ppm=0,WaterUg=0;
};

struct Plot
{
    std::array<Point,9> Samples{};
    int Last=0,Focus=0;
    const Point* Cursor() const {return Last>=1 && Last<=8 && Focus>=0 && Focus<=Last ? &Samples[Focus] : nullptr;}
};

// Evaluate each stop from the original reading, never from an already
// rounded stop. Dry grams times ppm gives integer micrograms of water.
inline std::optional<Plot> Trace(const MoistureState& p,int step)
{
    const auto& i=p.Last;
    if (step<0 || step>8 || !ValidMoisture(p) ||
        p.Revision!=1 || i.KilnWatts || i.EnergyBudgetJ || i.ControlSafe ||
        i.KilnTau!=i.PassiveTau || i.KilnPpm!=i.PassivePpm) return {};
    Plot plot;
    const auto span=i.End-i.Start;
    plot.Last=int(std::min<std::uint64_t>(8,span));
    plot.Focus=step%(plot.Last+1);
    for (int n=0;n<=plot.Last;++n)
    {
        auto sample=i;
        const auto elapsed=span*std::uint64_t(n)/std::uint64_t(plot.Last);
        sample.End=i.Start+elapsed;
        const auto ppm=n ? CalculateMoisture(p.LastStartPpm,sample).Ppm : p.LastStartPpm;
        plot.Samples[n]={elapsed,ppm,p.DryGrams*ppm};
    }
    if (plot.Samples[plot.Last].Ppm!=p.Ppm) return {};
    return plot;
}

}
