#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <optional>

// Existing 202 slot 1 only. Local shaft about (4,-2) cm, +Z from tree
// pivot. This bounds a continuous belt, NOT a rigid claw or a load rating.
// Caller independently verifies the registered original carrier, mounted
// and packed display (including actual scale), unchanged material lock,
// live site, peers, body and sweep at impact and throughout the hold.
namespace Verdant::Arbor::BowerBand
{
inline constexpr char Asset[]="/Game/UnwrittenLands/Verdant/Arbor/SM_Folia_Bower.SM_Folia_Bower";
inline constexpr char PackageSha256[]="8e96966c68268c2df9de1147988f48e3ca99c3e2690fb678078adc3897fd86e0";
struct Tier
{
    unsigned Triangles;
    double Inner,Outer,Skin; // local cm, last column includes old bark scars
};
inline constexpr std::array<Tier,4> Tiers{{
    {25677,14.235,17.430,17.733},
    { 7561,14.235,17.430,17.430},
    { 2627,14.008,17.228,17.228},
    {  518,13.766,17.153,17.153}
}};
inline constexpr double Bottom=179.,Top=258.,Radius=16.;
struct Fit
{
    double InwardCm,OutwardCm,RailGapCm,LowCm,HighCm;
};
inline constexpr bool Finite(double n)
{
    return ((std::bit_cast<std::uint64_t>(n)>>52)&2047ull)!=2047ull;
}

// Inputs after slot and asset verification. World cm except uniformScale.
// Errors are upper bounds INCLUDING pose, carrier, scale, axis, quantization,
// path and belt alignment uncertainty over this whole band. Never assume zero
// for registered gameplay. For a slanted device increase halfCm to enclose
// every pad, rail and flange in Z. Low/High are admissible impact heights.
// 5 cm is the nearest rail surface outside the physical capsule, not its axis.
inline constexpr std::optional<Fit> Measure(unsigned form,unsigned slot,bool slope,
    double uniformScale,double hitAbovePivotCm,double radialErrorCm,double verticalErrorCm,
    double halfCm=14.)
{
    if (form!=202 || slot!=1 || slope ||
        !Finite(uniformScale) || !Finite(hitAbovePivotCm) ||
        !Finite(radialErrorCm) || !Finite(verticalErrorCm) || !Finite(halfCm) ||
        uniformScale<.90 || uniformScale>1.06 || radialErrorCm<0. ||
        verticalErrorCm<0. || halfCm<14.) return {};
    const double inset=(Radius-Tiers[3].Inner)*uniformScale+radialErrorCm;
    const double bulge=(Tiers[0].Skin-Radius)*uniformScale+radialErrorCm;
    const double low=Bottom*uniformScale+verticalErrorCm+halfCm;
    const double high=Top*uniformScale-verticalErrorCm-halfCm;
    if (inset>6. || bulge>2. || hitAbovePivotCm<low || hitAbovePivotCm>high) return {};
    return Fit{inset,bulge,5.-bulge,low,high};
}
static_assert(Measure(202,1,false,.9948992097071496,215.,.20,1.).has_value());
static_assert(!Measure(202,1,false,.9948992097071496,215.,.28,1.));
static_assert(!Measure(202,1,false,1.,300.,0.,0.));
static_assert(!Measure(302,0,false,1.,215.,0.,0.));
static_assert(!Measure(202,1,true,1.,215.,0.,0.));
}
