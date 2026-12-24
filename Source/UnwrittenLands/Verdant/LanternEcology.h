#pragma once
#include "LanternRules.h"
namespace Verdant::Lantern::Ecology
{
using Rules::Unit;
using Rules::CoverKey;
inline constexpr unsigned SamplesPerCell=3, BatchLimit=6, ResidentTileLimit=225;
inline constexpr unsigned CellLimit=Rules::CoverTileSide*Rules::CoverTileSide;
inline constexpr unsigned ResidentPlantLimit=ResidentTileLimit*Rules::CoverTileBudget;
enum class Role:unsigned char { Grass,Fern,Bloom,Moss };
struct Site { double Moisture,Exposure,Bedrock,Slope,Channel,Water,Shade,Pocket; };
constexpr double Fraction(double a){return a-int(a);}
struct Offset {double X,Y;};
constexpr Offset RootSample(std::uint64_t seed,unsigned attempt)
{
    // Three distinct strata, away from cell edges. One accepted root per cell,
    // independent of tile admission ordering or neighbouring loaded tiles.
    return {.18+.64*Fraction(Unit(seed^0x231ULL)+double(attempt)/3.),
            .18+.64*Fraction(Unit(seed^0x47fULL)+double(attempt)*.61803398875)};
}
constexpr double Pocket(double coarse,double fine)
{
    return std::clamp(.74*coarse+.26*fine,0.,1.);
}
constexpr bool Safe(Site s)
{
    return s.Moisture>=0.&&s.Moisture<=1.&&s.Exposure>=0.&&s.Exposure<=1.&&
        s.Bedrock>=0.&&s.Bedrock<.72&&s.Slope>=0.&&s.Slope<=.48&&
        s.Channel>=2.8&&s.Water>=2.8&&s.Shade>=0.&&s.Shade<=1.&&s.Pocket>=0.&&s.Pocket<=1.;
}
constexpr double Chance(Site s)
{
    if(!Safe(s))return 0.;
    // Prefer moist sheltered fern beds; keep exposed pockets and glades.
    // Contrast is spatially coherent; no independent blanket density increase.
    const double soil=1.-s.Bedrock;
    const double rich=(.28+.48*s.Moisture+.27*s.Shade)*soil;
    const double shelter=.76+.24*s.Shade-.18*s.Exposure;
    const double pocket=.11+.55*s.Pocket+1.03*s.Pocket*s.Pocket;
    return std::clamp(rich*shelter*pocket,0.,.84);
}
constexpr Role Species(Site s,double roll)
{
    const double flower=.085*s.Exposure*(1.-s.Shade)*(.3+.7*s.Moisture);
    const double moss=(s.Bedrock>.16 && s.Shade>.28) ?
        .28*s.Moisture*s.Shade*std::clamp((s.Bedrock-.16)*3.,0.,1.) : 0.;
    const double fern=(.13+.70*s.Shade*(.40+.60*s.Moisture))*(1.-.42*s.Exposure)*(.58+.42*s.Pocket);
    if(roll<flower)return Role::Bloom;
    if(roll<flower+moss)return Role::Moss;
    if(roll<flower+moss+fern)return Role::Fern;
    return Role::Grass;
}
constexpr unsigned Variant(Role role,std::uint64_t key,unsigned offers,double pocket)
{
    // Sparse tiles retain one mesh per role; only rich coherent patches may
    // split a second batch. Never spawn one component per individual plant.
    return (role==Role::Grass||role==Role::Fern) && offers>=48u && pocket>=.58 && Unit(key^0x1923u)<.34?1u:0u;
}
constexpr unsigned VariantIndex(unsigned count,std::uint64_t key,unsigned variant)
{
    if(!count || variant>1u || (variant && count<2u))return count;
    const auto base=Rules::Mix(key)%count;
    return unsigned(variant?(base+1u+Rules::Mix(key^0x879ca3ull)%(count-1u))%count:base);
}
constexpr unsigned Batch(Role role,unsigned variant)
{
    return role==Role::Grass?variant:role==Role::Fern?2u+variant:role==Role::Bloom?4u:5u;
}
constexpr bool Living(Role role){return role!=Role::Moss;}
constexpr double StemGain(Role role)
{
    return role==Role::Grass?.33:role==Role::Fern?.26:role==Role::Bloom?.20:0.;
}
inline double Scale(Role role,double widthCm,double depthCm,double heightCm,std::uint64_t seed,double pocket)
{
    if(!(widthCm>1.&&depthCm>1.&&heightCm>1.))return 0.;
    const double footprint=std::max(widthCm,depthCm);
    // Never create a false walkable obstacle from decorative moss-covered
    // stone: centimetre-scale pieces only, source proportions preserved.
    if(role==Role::Moss)return std::min({.70,35./footprint,10./heightCm});
    const double base=role==Role::Fern?.86+.28*pocket:.70;
    const double variation=role==Role::Fern?.21:.49;
    const double targetWidth=role==Role::Fern?140.:122.;
    return std::min(base+variation*Unit(seed),targetWidth/footprint);
}
inline double ClearanceM(Role role,double widthCm,double depthCm,double heightCm,double scale)
{
    // Enclose the rotated scan footprint in a circle, not merely max(X,Y).
    // Actual living-ground shader: bent <=36cm, sideways <=.34+.12 of bent.
    // Bound even maximum gust, plus 5cm geometric/seat safety. Moss is static.
    const double bend=std::min(36.,heightCm*scale*StemGain(role));
    const double displacement=bend*std::hypot(1.,.46);
    // Actual terrain normal gate z>=.89 bounds tilt projection by sin(.48).
    const double lean=heightCm*scale*std::sin(.48);
    return .01*(.5*std::hypot(widthCm,depthCm)*scale+displacement+lean+5.);
}
constexpr double CanonicalHeelGapCm(Role role)
{
    // Overlapping leaves are normal in a woodland; distinct roots are not
    // coincident. Canonical grazing/forage transforms and IDs stay unchanged.
    return role==Role::Fern?29.:role==Role::Moss?24.:27.;
}
static_assert(ResidentPlantLimit==16200u && BatchLimit==6u && SamplesPerCell==3u);
}
