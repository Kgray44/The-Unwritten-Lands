#pragma once

#include "FrameWindow.h"
#include <charconv>
#include <string_view>

namespace Unwritten::Observatory
{
// Versioned aggregate, not a qualification manifest. No arbitrary tags, raw
// command line, scene names or user data. Caller owns private persistence.
class FSummaryJson
{
public:
    std::string_view Encode(const FSummary& S)
    {
        Used = 0;
        bValid = S.Count > 0;
        if (!bValid) return {};
        Text("{\"schema\":"); Number(S.Version);
        Text(",\"clock\":");
        switch (S.Clock)
        {
        case EClock::EngineEndFrame: Text("\"engine_end_frame\""); break;
        case EClock::CsvFrameTime: Text("\"csv_frame_time\""); break;
        case EClock::RenderedFrame: Text("\"rendered_frame\""); break;
        default: return {};
        }
        Text(",\"accepted\":"); Number(S.Accepted);
        Text(",\"captured_ms\":"); Number(S.CapturedMs);
        Text(",\"valid\":"); Text(S.Valid() ? "true" : "false");
        Text(",\"rejected\":"); Number(S.Rejected);
        Text(",\"photograph\":"); Text(S.HasPhotograph ? "true" : "false");
        Text(",\"window\":{\"n\":"); Number(S.Count);
        Text(",\"elapsed_ms\":"); Number(S.ElapsedMs);
        Text(",\"mean_ms\":"); Number(S.MeanMs);
        Text(",\"mean_hz\":"); Number(S.MeanHz);
        Text(",\"rendered_hz\":");
        if (const auto Hz = S.RenderedHz()) Number(*Hz);
        else Text("null");
        Text(",\"median_ms\":"); Number(S.MedianMs);
        Text(",\"p95_ms\":"); Number(S.P95Ms);
        Text(",\"p99_ms\":"); Number(S.P99Ms);
        Text(",\"max_ms\":"); Number(S.MaximumMs);
        Text(",\"low_1pct_hz\":"); Number(S.Low1PctHz);
        Text(",\"budget_ms\":"); Number(S.BudgetMs);
        Text(",\"over_budget\":"); Number(S.OverBudget);
        Text(",\"over_33_3_ms\":"); Number(S.Over33);
        Text(",\"over_50_ms\":"); Number(S.Over50);
        Text(",\"worst_interval\":"); Number(S.WorstInterval);
        Text(",\"worst_markers\":"); Number(S.Worst.Markers);
        Text(",\"game_ms\":"); Series(S.Game);
        Text(",\"render_ms\":"); Series(S.Render);
        Text(",\"rhi_ms\":"); Series(S.Rhi);
        Text(",\"gpu_ms\":"); Series(S.Gpu);
        Text("},\"session\":{");
        static constexpr std::string_view Keys[] = {
            "process_resident_bytes", "process_commit_bytes", "available_ram_bytes", "total_ram_bytes",
            "local_gpu_used_bytes", "local_gpu_budget_bytes", "shared_gpu_bytes", "texture_pool_bytes",
            "nanite_bytes", "vsm_pages", "render_target_bytes", "grass_tiles", "pending_tiles",
            "submitted_instances", "visible_instances", "water_queries", "environment_samples",
            "collision_ready", "generation_ms", "registration_ms", "physics_ms", "environment_ms",
            "ui_ms", "animation_ms", "presented_hz", "generated_hz"
        };
        static_assert(std::size(Keys) == static_cast<std::size_t>(ECounter::Count));
        for (std::size_t I = 0; I < S.Session.size(); ++I)
        {
            Text(I ? ",\"" : "\""); Text(Keys[I]); Text("\":");
            Series(S.Session[I]);
        }
        Text("}}");
        return bValid ? std::string_view(Buffer.data(), Used) : std::string_view{};
    }

private:
    void Text(std::string_view Value)
    {
        if (Value.size() > Buffer.size() - Used) { bValid = false; return; }
        Value.copy(Buffer.data() + Used, Value.size());
        Used += Value.size();
    }

    template<typename T>
    void Number(T Value)
    {
        if (!std::isfinite(static_cast<double>(Value))) { bValid = false; return; }
        auto End = std::to_chars(Buffer.data() + Used, Buffer.data() + Buffer.size(), Value);
        if (End.ec != std::errc{}) { bValid = false; return; }
        Used = static_cast<std::size_t>(End.ptr - Buffer.data());
    }

    void Series(const FSeries& Values)
    {
        if (!Values.Samples) { Text("null"); return; }
        Text("{\"n\":"); Number(Values.Samples);
        Text(",\"source\":");
        Text(Values.Source == ESource::WindowsMemory ? "\"windows_memory\"" : "\"supplied\"");
        Text(",\"last_ms\":"); Number(Values.LastMs);
        Text(",\"period_ms\":");
        if (const auto Period = Values.PeriodMs()) Number(*Period);
        else Text("null");
        Text(",\"last_interval\":"); Number(Values.LastInterval);
        Text(",\"latest\":"); Number(Values.Latest);
        Text(",\"peak\":"); Number(Values.Peak);
        Text(",\"mean\":"); Number(Values.Mean);
        Text("}");
    }

    std::array<char, 16384> Buffer;
    std::size_t Used = 0;
    bool bValid = false;
};
}
