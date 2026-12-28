#pragma once
#include "Measurements.h"
#include <algorithm>

namespace Keystone::CanoeCrossRule
{
// Read-only stock dimensions for a game canoe drawing. No stock identity,
// authorization or fit certificate: full layout and tool checks are separate.
struct Dimensions
{
    Microns Length{},Width{},Depth{},Error{};
    Microns Head{},Tail{};
};
enum class Margin { Missing, Short, Uncertain, Clear };
struct Band
{
    Microns Low=0,High=0;
    Margin State=Margin::Missing;
};
inline Band CompareAxis(Microns observed,Microns error,Microns needed)
{
    if (observed<=0 || observed>MaxLength || error<=0 || error>1000 || needed<=0 || needed>MaxLength)
        return {};
    const auto gap=observed-needed;
    return {gap-error,gap+error,gap+error<0 ? Margin::Short : gap<error ? Margin::Uncertain : Margin::Clear};
}
inline constexpr Microns Paddle=200000,Allowance=5000;
struct Reading
{
    std::int32_t ComparedBeam=0;
    Band Width{},Length{},Depth{};
    std::int32_t NarrowTo=0;
};
// These are minimum stock dimensions, not an accepted outline. A narrower
// suggestion leaves the drawing unchanged and must pass the full layout.
inline Reading CompareStock(const Dimensions& d,std::int32_t beam,std::int32_t floor,std::int32_t wall)
{
    if (beam<0 || beam>1000 || floor<35 || floor>100 || wall<30 || wall>85 ||
        d.Head<0 || d.Tail<0 || d.Head>MaxLength || d.Tail>MaxLength) return {};
    Reading out;
    out.ComparedBeam=std::max({beam,490,400+2*wall});
    beam=out.ComparedBeam;
    out.Width=CompareAxis(d.Width,d.Error,1000LL*beam+Paddle+Allowance);
    out.Length=CompareAxis(d.Length,d.Error,2600000+d.Head+d.Tail);
    out.Depth=CompareAxis(d.Depth,d.Error,1000LL*std::max(255,200+floor));
    if ((out.Width.State==Margin::Short || out.Width.State==Margin::Uncertain) &&
        out.Length.State==Margin::Clear && out.Depth.State==Margin::Clear && !d.Head && !d.Tail)
    {
        const auto limit=std::min<Microns>(850,(d.Width-d.Error-Paddle-Allowance)/1000);
        if (limit>=std::max(490,400+2*wall) && limit<beam)
            out.NarrowTo=static_cast<std::int32_t>(limit);
    }
    return out;
}
}
