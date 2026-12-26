#pragma once
#include "Advisor.h"
#include "Registry.h"
#include <iomanip>
#include <iterator>
#include <locale>
#include <sstream>
#include <string_view>
namespace Compass::Advisor {
enum class LightingPath { Unknown, Conventional, SoftwareLumen, HardwareLumen };
enum class SettingSource { Unknown, Default, Saved, Device, RuntimeOverride, Pending };
struct DiagnosticField {Id Key;std::optional<Value> Requested,Effective;SettingSource Source=SettingSource::Unknown;bool Modified=false,RestartPending=false;};
struct DiagnosticInput {std::string BuildRevision;LightingPath Lighting=LightingPath::Unknown;std::optional<bool> HardwareCapable,HardwareRunning;std::optional<Context> Display;Snapshot Measurements;std::vector<DiagnosticField> Settings;};
// Explicit admission list, not a broad dump of the setting registry. Never
// export names, device identity, arbitrary text, keybinds, world coordinates,
// personal/relationship/recording preferences, paths, endpoints or secrets.
inline bool Reportable(std::string_view id){
    static constexpr std::string_view allowed[]={
        "Display.FrameLimit","Display.HDR.Black","Display.HDR.Enabled","Display.HDR.ExposureTenths","Display.HDR.Ink","Display.HDR.Peak","Display.HDR.SDRBrightness","Display.HDR.White","Display.Mode","Display.Resolution.Height","Display.Resolution.Width","Display.VSync",
        "Graphics.Detail.AntiAliasing","Graphics.Detail.Effects","Graphics.Detail.Foliage","Graphics.Detail.GI","Graphics.Detail.Landscape","Graphics.Detail.PostProcessing","Graphics.Detail.Reflections","Graphics.Detail.RenderScale","Graphics.Detail.Shading","Graphics.Detail.Shadows","Graphics.Detail.Textures","Graphics.Detail.ViewDistance",
        "Graphics.Hardware.ForestShade","Graphics.Hardware.Lumen","Graphics.Hardware.Mist","Graphics.Hardware.RayTracing","Graphics.Hardware.ReflectionHitLighting","Graphics.Hardware.Sun","Graphics.Hardware.SunSamples","Graphics.Image.AA","Graphics.Image.Bloom","Graphics.Image.CloudRays","Graphics.Image.ColorFringe","Graphics.Image.ContactShadows","Graphics.Image.DepthOfField","Graphics.Image.DynamicResolution","Graphics.Image.FilmGrain","Graphics.Image.FogDetail","Graphics.Image.IndirectAO","Graphics.Image.IndirectDetail","Graphics.Image.LensFlare","Graphics.Image.ShadowDistance","Graphics.Image.Sharpen"};
    return std::find(std::begin(allowed),std::end(allowed),id)!=std::end(allowed);
}
inline bool SafeToken(std::string_view t){return !t.empty()&&t.size()<=80&&std::all_of(t.begin(),t.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.';});}
inline std::optional<std::string> SafeValue(const Definition& d,const std::optional<Value>& v){
    if(!v)return std::string("null");
    if(!CheckValue(d,*v))return {};
    std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17);
    if(const auto* flag=std::get_if<bool>(&*v))o<<(*flag?"true":"false");
    else if(const auto* number=std::get_if<std::int64_t>(&*v))o<<*number;
    else if(const auto* scalar=std::get_if<double>(&*v)){if(!std::isfinite(*scalar))return {};o<<*scalar;}
    else if(const auto* token=std::get_if<std::string>(&*v)){if(d.Type!=Kind::Enumeration||!SafeToken(*token))return {};o<<'"'<<*token<<'"';}
    else return {};
    return o.str();
}
inline std::optional<std::string> RedactedReport(const Registry& registry,const DiagnosticInput& input,bool explicitReviewed){
    if(!explicitReviewed||input.Settings.size()>1024||input.BuildRevision.size()!=40||std::any_of(input.BuildRevision.begin(),input.BuildRevision.end(),[](char c){return !((c>='0'&&c<='9')||(c>='a'&&c<='f'));}))return {};
    std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17);
    const auto optBool=[&](std::optional<bool> b){if(b)o<<(*b?"true":"false");else o<<"null";};
    const auto metric=[&](std::string_view name,const Metric& m){o<<'"'<<name<<"\":{\"value\":";const bool measured=m.Value&&m.Status==Quality::Measured&&std::isfinite(*m.Value)&&*m.Value>=0.;if(measured)o<<*m.Value;else o<<"null";o<<",\"status\":"<<unsigned(measured?Quality::Measured:m.Status==Quality::Measured?Quality::Invalid:m.Status)<<'}';};
    o<<"{\"schema\":1,\"build\":\""<<input.BuildRevision<<"\",\"active_lighting\":"<<unsigned(input.Lighting)<<",\"hardware_capable\":";optBool(input.HardwareCapable);o<<",\"hardware_running\":";optBool(input.HardwareRunning);
    o<<",\"display\":";
    if(input.Display){const auto& d=*input.Display;o<<"{\"output_width\":"<<d.OutputWidth<<",\"output_height\":"<<d.OutputHeight<<",\"internal_width\":"<<d.InternalWidth<<",\"internal_height\":"<<d.InternalHeight<<",\"hdr\":"<<(d.Hdr?"true":"false")<<'}';}else o<<"null";
    o<<",\"measurement\":{";
    const auto& s=input.Measurements;o<<"\"clock\":"<<unsigned(s.Source)<<",\"samples\":"<<s.Samples<<",\"clean\":"<<(s.Clean?"true":"false")<<',';
    metric("engine_hz",s.EngineHz);o<<',';metric("rendered_hz",s.RenderedHz);o<<',';metric("presented_hz",s.PresentedHz);o<<',';metric("generated_hz",s.GeneratedHz);o<<',';metric("p95_ms",s.P95Ms);o<<',';metric("p99_ms",s.P99Ms);o<<',';metric("game_ms",s.GameMs);o<<',';metric("render_ms",s.RenderMs);o<<',';metric("gpu_ms",s.GpuMs);o<<',';metric("vram_used_bytes",s.LocalVramUsed);o<<',';metric("vram_budget_bytes",s.LocalVramBudget);o<<"},\"settings\":[";
    bool first=true;std::set<Id> seen;
    for(const auto& field:input.Settings){
        if(!Reportable(field.Key)||!seen.insert(field.Key).second)continue;
        auto* def=registry.Find(field.Key);if(!def||def->Classification!=Privacy::Ordinary||def->Permission!=Authority::Personal)continue;
        auto requested=SafeValue(*def,field.Requested),effective=SafeValue(*def,field.Effective);if(!requested||!effective)continue;
        if(!first)o<<',';first=false;o<<"{\"id\":\""<<field.Key<<"\",\"requested\":"<<*requested<<",\"effective\":"<<*effective<<",\"source\":"<<unsigned(field.Source)<<",\"modified\":"<<(field.Modified?"true":"false")<<",\"restart_pending\":"<<(field.RestartPending?"true":"false")<<'}';
    }
    o<<"]}";return o.str();
}
}
