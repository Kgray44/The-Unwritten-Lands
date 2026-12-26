#pragma once
#include "../Performance/Observatory/FrameWindow.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace Compass::Advisor {
namespace O=Unwritten::Observatory;
enum class Rate { Engine, Rendered, Presented, Generated };
enum class Quality { Measured, Missing, Stale, Invalid, WrongClock };
enum class Limit { Unknown, WithinBudget, OutputLimit, GameThread, RenderThread, Gpu, Mixed };
struct Metric { std::optional<double> Value; Quality Status=Quality::Missing; };
inline Metric Known(double v){return std::isfinite(v)&&v>=0.?Metric{v,Quality::Measured}:Metric{{},Quality::Invalid};}
inline Metric Read(const O::FSeries& s,double now,double maximumAge=2000.){
    if(!s.Valid())return {};
    auto age=s.AgeMs(now);if(!age)return {{},Quality::Invalid};
    if(*age>maximumAge)return {{},Quality::Stale};
    return Known(s.Latest);
}
struct FrameGoal { double Hertz=60.; Rate Clock=Rate::Engine; double Percentile=.95; };
inline std::optional<double> Budget(const FrameGoal& goal){
    if(!std::isfinite(goal.Hertz)||goal.Hertz<15.||goal.Hertz>1000.||(goal.Percentile!=.95&&goal.Percentile!=.99))return {};
    return 1000./goal.Hertz;
}
struct Snapshot {
    Metric EngineHz,RenderedHz,PresentedHz,GeneratedHz,MeanMs,MedianMs,P95Ms,P99Ms,LowOnePctHz;
    Metric GameMs,RenderMs,RhiMs,GpuMs,LocalVramUsed,LocalVramBudget,AvailableRam,TotalRam;
    std::uint64_t Samples=0,Accepted=0,Rejected=0;double WindowMs=0.;std::size_t Hitch33=0,Hitch50=0;
    O::EClock Source=O::EClock::EngineEndFrame;bool Clean=false;
};
// Read from the existing Observatory, never a second per-frame sampler.
inline Snapshot From(const O::FSummary& s,double now){
    Snapshot out;out.Source=s.Clock;out.Samples=s.Count;out.Accepted=s.Accepted;out.Rejected=s.Rejected;
    out.WindowMs=s.ElapsedMs;out.Hitch33=s.Over33;out.Hitch50=s.Over50;out.Clean=s.CleanTiming()&&s.Count>=30&&std::isfinite(now)&&now>=s.CapturedMs&&now-s.CapturedMs<=2000.;
    if(out.Clean){
        out.MeanMs=Known(s.MeanMs);out.MedianMs=Known(s.MedianMs);out.P95Ms=Known(s.P95Ms);out.P99Ms=Known(s.P99Ms);out.LowOnePctHz=Known(s.Low1PctHz);
        if(s.Clock==O::EClock::RenderedFrame)out.RenderedHz=Known(s.MeanHz);else if(s.Clock==O::EClock::EngineEndFrame||s.Clock==O::EClock::CsvFrameTime)out.EngineHz=Known(s.MeanHz);
        const auto mean=[&](const O::FSeries& series){
            if(series.Samples*5<s.Count*4)return Metric{};
            auto latest=Read(series,now);return latest.Status==Quality::Measured?Known(series.Mean):latest;
        };
        out.GameMs=mean(s.Game);out.RenderMs=mean(s.Render);out.RhiMs=mean(s.Rhi);out.GpuMs=mean(s.Gpu);
    }
    if(s.CleanTiming()&&s.Count>=30&&!out.Clean){out.MeanMs.Status=out.MedianMs.Status=out.P95Ms.Status=out.P99Ms.Status=out.LowOnePctHz.Status=Quality::Stale;}
    const auto get=[&](O::ECounter key){return Read(s.Session[static_cast<std::size_t>(key)],now);};
    out.PresentedHz=get(O::ECounter::PresentedHz);out.GeneratedHz=get(O::ECounter::GeneratedHz);
    out.LocalVramUsed=get(O::ECounter::LocalGpuUsedBytes);out.LocalVramBudget=get(O::ECounter::LocalGpuBudgetBytes);
    out.AvailableRam=get(O::ECounter::AvailableRamBytes);out.TotalRam=get(O::ECounter::TotalRamBytes);
    return out;
}
struct Context {
    std::optional<double> OutputMaxHz,FrameCapHz;
    std::uint32_t OutputWidth=0,OutputHeight=0,InternalWidth=0,InternalHeight=0;
    bool Hdr=false; // only caller's actual active display evidence
};
struct Assessment { Limit Bottleneck=Limit::Unknown;std::optional<double> BudgetMs,MeasuredPercentileMs,VramFraction,RamUsedFraction;std::string Explanation; };
inline Assessment Evaluate(const Snapshot& s,const FrameGoal& goal,const Context& ctx){
    Assessment a;a.BudgetMs=Budget(goal);
    if(s.LocalVramUsed.Value&&s.LocalVramBudget.Value&&*s.LocalVramBudget.Value>0.)a.VramFraction=*s.LocalVramUsed.Value/ *s.LocalVramBudget.Value;
    if(s.AvailableRam.Value&&s.TotalRam.Value&&*s.TotalRam.Value>0.&&*s.AvailableRam.Value<=*s.TotalRam.Value)a.RamUsedFraction=1.-*s.AvailableRam.Value/ *s.TotalRam.Value;
    if(!a.BudgetMs){a.Explanation="Invalid frame-rate target.";return a;}
    const auto below=[&](std::optional<double> v){return v&&std::isfinite(*v)&&*v>0.&&*v+0.01<goal.Hertz;};
    if((goal.Clock==Rate::Presented&&below(ctx.OutputMaxHz))||((goal.Clock==Rate::Engine||goal.Clock==Rate::Rendered)&&below(ctx.FrameCapHz))){a.Bottleneck=Limit::OutputLimit;a.Explanation="The active cap or display limit is below this target.";return a;}
    const bool matching=(goal.Clock==Rate::Rendered&&s.Source==O::EClock::RenderedFrame)||(goal.Clock==Rate::Engine&&s.Source!=O::EClock::RenderedFrame);
    if(!matching||!s.Clean){a.Explanation="A matched clean timing window for the requested rate is unavailable; other rate counters are not substitutes.";return a;}
    a.MeasuredPercentileMs=goal.Percentile==.95?s.P95Ms.Value:s.P99Ms.Value;
    if(!a.MeasuredPercentileMs){a.Explanation="Selected percentile not measured.";return a;}
    if(*a.MeasuredPercentileMs<=*a.BudgetMs){a.Bottleneck=Limit::WithinBudget;a.Explanation="The selected measured percentile meets the target in this recorded window.";return a;}
    if(!s.GameMs.Value||!s.RenderMs.Value||!s.GpuMs.Value){a.Explanation="Frame budget missed; complete overlapping game/render/GPU timing evidence is absent.";return a;}
    const double game=*s.GameMs.Value,render=std::max(*s.RenderMs.Value,s.RhiMs.Value.value_or(0.)),gpu=*s.GpuMs.Value;
    const double cpu=std::max(game,render),dominant=std::max(cpu,gpu),margin=std::max(.5,.10*dominant);
    if(dominant<.65* *a.MeasuredPercentileMs){a.Explanation="Frame tail exceeds the available average unit timing evidence; no bottleneck attribution.";return a;}
    if(gpu>cpu+margin){a.Bottleneck=Limit::Gpu;a.Explanation="GPU timing dominates the available overlapping unit timings; evaluate reversible GPU-side choices.";}
    else if(cpu>gpu+margin){a.Bottleneck=game>render+margin?Limit::GameThread:render>game+margin?Limit::RenderThread:Limit::Mixed;a.Explanation="CPU unit timing dominates; reducing image quality may not help the constrained thread.";}
    else{a.Bottleneck=Limit::Mixed;a.Explanation="Unit timings are close; controlled comparison is needed before assigning cause.";}
    return a;
}
enum class Resource { Game, Render, Gpu, Memory };
// Values are supplied by the settings owner. No fictional provider IDs or
// guesses of saving percentages. The advisor never writes settings.
struct Candidate {std::string Id,Current,Proposed,Reason,VisualTradeoff;Resource Affects=Resource::Gpu;bool Supported=false,Reversible=false,Local=false,ChangesAuthority=false;};
inline std::vector<Candidate> Candidates(const Assessment& a,const std::vector<Candidate>& options,const std::set<std::string>& protectedIds){
    std::vector<Candidate> out;std::set<std::string> seen;
    for(const auto& c:options){
        if(c.Id.empty()||c.Current==c.Proposed||c.Reason.empty()||c.VisualTradeoff.empty()||!c.Supported||!c.Reversible||!c.Local||c.ChangesAuthority||protectedIds.count(c.Id)||!seen.insert(c.Id).second)continue;
        const bool match=(a.Bottleneck==Limit::Gpu&&c.Affects==Resource::Gpu)||(a.Bottleneck==Limit::GameThread&&c.Affects==Resource::Game)||(a.Bottleneck==Limit::RenderThread&&c.Affects==Resource::Render)||(a.VramFraction&&*a.VramFraction>=.90&&c.Affects==Resource::Memory);
        if(match){out.push_back(c);if(out.size()==12)break;}
    }
    return out;
}
enum class Segment { HighwoodEdge,LanternWalk,Mountain,Waterfall,OceanStorm,Workshop,Settlement,Glider };
struct Route {
    Segment Scene=Segment::HighwoodEdge;std::uint32_t Version=0,Width=0,Height=0;
    std::uint64_t Build=0,Fixture=0,Camera=0,Conditions=0,Simulation=0;
    bool Hdr=false;
    bool Valid() const{return Version&&Width&&Height&&Build&&Fixture&&Camera&&Conditions&&Simulation;}
    bool operator==(const Route&)const=default;
};
struct Pass { Route Where;Snapshot Readings;bool Candidate=false;bool Warm=false;std::uint32_t Order=0; };
enum class Comparison { Invalid, Inconclusive, Improved, Regressed };
struct Delta {Comparison Result=Comparison::Invalid;double BaselineMs=0,CandidateMs=0,DeltaMs=0,VariationMs=0;std::size_t Repeats=0;};
inline Delta Compare(const std::vector<Pass>& passes,FrameGoal goal){
    Delta out;if(!Budget(goal)||passes.size()<4||passes.size()>24||passes.size()%2)return out;
    std::vector<double> baseline,candidate;
    const auto& route=passes.front().Where;const auto clock=passes.front().Readings.Source;
    if(!route.Valid()||goal.Clock==Rate::Presented||goal.Clock==Rate::Generated||((goal.Clock==Rate::Rendered)!=(clock==O::EClock::RenderedFrame)))return out;
    for(std::size_t i=0;i<passes.size();++i){
        const auto& p=passes[i];if(!p.Warm||!p.Readings.Clean||p.Readings.Samples<30||p.Where!=route||p.Readings.Source!=clock||p.Order!=i+1)return out;
        // Counterbalanced AB, BA, AB, BA, rather than a warm-up bias.
        const bool expected=(i%4==1||i%4==2);if(p.Candidate!=expected)return out;
        const auto value=goal.Percentile==.95?p.Readings.P95Ms.Value:p.Readings.P99Ms.Value;
        if(!value||!std::isfinite(*value)||*value<=0.)return out;
        (p.Candidate?candidate:baseline).push_back(*value);
    }
    auto median=[](std::vector<double>& v){std::sort(v.begin(),v.end());return (v[(v.size()-1)/2]+v[v.size()/2])*.5;};
    out.BaselineMs=median(baseline);out.CandidateMs=median(candidate);out.DeltaMs=out.CandidateMs-out.BaselineMs;out.Repeats=baseline.size();
    out.VariationMs=std::max({baseline.back()-baseline.front(),candidate.back()-candidate.front(),.20});
    out.Result=std::abs(out.DeltaMs)<=out.VariationMs?Comparison::Inconclusive:out.DeltaMs<0.?Comparison::Improved:Comparison::Regressed;
    return out;
}
// Explicit stepwise tuner policy. The executor is the canonical settings
// transaction owner; the policy emits decisions, never alters a profile.
enum class Next { Wait, SuggestOne, Keep, Rollback, Stop };
class BoundedTuning {
    bool Enabled=false,Pending=false;unsigned Applied=0,Maximum=3;double Started=0.,Before=0.;
public:
    bool Enable(bool explicitOptIn,unsigned steps){if(!explicitOptIn||steps<1||steps>8||Pending)return false;Enabled=true;Maximum=steps;Applied=0;return true;}
    bool Begin(double now,double baselineMs){if(!Enabled||Pending||Applied>=Maximum||!std::isfinite(now)||!std::isfinite(baselineMs)||now<0.||baselineMs<=0.)return false;Pending=true;Started=now;Before=baselineMs;++Applied;return true;}
    Next Observe(double now,std::optional<double> after,bool unstable,double budget){
        if(!Enabled)return Next::Stop;
        if(unstable){const bool rollback=Pending;Pending=false;Enabled=false;return rollback?Next::Rollback:Next::Stop;}
        if(!std::isfinite(now)||!std::isfinite(budget)||budget<=0.)return Next::Wait;
        if(!Pending)return Applied>=Maximum?Next::Stop:Next::SuggestOne;
        if(now<Started+5.||!after||!std::isfinite(*after)||*after<=0.)return Next::Wait;
        Pending=false;
        if(*after>Before+std::max(.5,Before*.08)){Enabled=false;return Next::Rollback;}
        if(*after<=budget||Before-*after<std::max(.25,Before*.03)||Applied>=Maximum){Enabled=false;return Next::Keep;}
        return Next::SuggestOne;
    }
};
}
