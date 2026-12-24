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
struct Site { double Moisture,Exposure,Bedrock,Slope,Channel,Water,Shade,Pocket;
    double Regrowth=0.,Moss=0.,Duff=0.,Leaves=0.,Needles=0.,Disturbance=0.; };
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
        s.Channel>=2.8&&s.Water>=2.8&&s.Shade>=0.&&s.Shade<=1.&&s.Pocket>=0.&&s.Pocket<=1.&&
        s.Regrowth>=0.&&s.Regrowth<=1.&&s.Moss>=0.&&s.Moss<=1.&&s.Duff>=0.&&s.Duff<=1.&&
        s.Leaves>=0.&&s.Leaves<=1.&&s.Needles>=0.&&s.Needles<=1.&&s.Disturbance>=0.&&s.Disturbance<=1.;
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
constexpr double Shelter(Site s)
{
    // Canonical floor ecology, not a camera/lighting estimate: protected
    // litter, duff and regrowth support a broken larger-leaf habitat.
    return std::max(s.Shade,.43*s.Duff+.34*s.Regrowth+.23*s.Leaves);
}
constexpr bool Core(Site s)
{
    const double living=std::max({s.Moisture,s.Regrowth,s.Moss,s.Duff,.7*s.Leaves+.3*s.Needles});
    return Safe(s)&&s.Pocket>=.49&&s.Disturbance<.68&&s.Exposure<.87&&
        (Shelter(s)>=.22||living>=.34);
}
constexpr Role Species(Site s,double roll)
{
    const double shelter=Shelter(s);
    const double moist=std::clamp(.55*s.Moisture+.25*s.Moss+.20*s.Duff,0.,1.);
    const double flower=.085*s.Exposure*(1.-shelter)*(.3+.7*s.Moisture);
    const double moss=(s.Bedrock>.12||s.Moss>.34) ?
        std::clamp(.18*moist*(.35+.65*shelter)*(.28+.72*s.Moss)+.12*s.Moss*(1.-s.Disturbance),0.,.16):0.;
    const double fern=std::clamp((.12+.68*shelter*(.44+.56*moist)+.20*s.Regrowth)*(1.-.42*s.Exposure)*
        (.52+.48*s.Pocket)+ (Core(s)?.12:0.),0.,.72);
    if(roll<flower)return Role::Bloom;
    if(roll<flower+moss)return Role::Moss;
    if(roll<flower+moss+fern)return Role::Fern;
    return Role::Grass;
}
constexpr bool PreferCore(unsigned coreOffers,unsigned offers)
{
    // A stable tile-level preference, not camera distance or visitation order.
    return offers>0u&&coreOffers<=offers&&coreOffers*5u>=offers*2u;
}
constexpr unsigned Variant(Role role,unsigned offers,bool preferredCore,bool siteCore)
{
    // Second batch only for mixed ecotones with enough admitted offers.
    return (role==Role::Grass||role==Role::Fern)&&offers>=32u&&preferredCore!=siteCore?1u:0u;
}
constexpr unsigned VariantIndex(unsigned count,std::uint64_t key,unsigned variant)
{
    if(!count || variant>1u || (variant && count<2u))return count;
    const auto base=Rules::Mix(key)%count;
    return unsigned(variant?(base+1u+Rules::Mix(key^0x879ca3ull)%(count-1u))%count:base);
}
constexpr bool VariantCore(Role role,unsigned variant,bool preferredCore)
{
    return (role==Role::Grass||role==Role::Fern)&& (variant==0u?preferredCore:!preferredCore);
}
constexpr unsigned PaletteVariantIndex(Role role,unsigned count,std::uint64_t key,unsigned variant,bool preferredCore)
{
    if(variant>1u)return count;
    const bool core=VariantCore(role,variant,preferredCore);
    if(role==Role::Grass)
    {
        // Exact LanternAssets.inl order: 0..2 large, 3..5 medium,
        // 6..7 small, 8..10 tall, 11..16 tiny. Disjoint pools guarantee
        // separate source meshes and avoid duplicate HISM material batches.
        if(count!=17u)return count;
        constexpr unsigned broad[]={0,1,2,8,9,10};
        constexpr unsigned fringe[]={3,4,5,6,7,11,12,13,14,15,16};
        return core?broad[Rules::Mix(key)%6u]:fringe[Rules::Mix(key^0x9a2bull)%11u];
    }
    if(role==Role::Fern)
    {
        // Native measurements A28.68/B42.77/C34.90/D21.31 cm. Keep real
        // larger B/C in colony interiors and A/D at their smaller margins.
        if(count!=4u)return count;
        constexpr unsigned broad[]={1,2},fringe[]={0,3};
        return core?broad[Rules::Mix(key)%2u]:fringe[Rules::Mix(key^0x9a2bull)%2u];
    }
    return variant==0u?VariantIndex(count,key,0u):count;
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
inline double Scale(Role role,double widthCm,double depthCm,double heightCm,std::uint64_t seed,double pocket,bool core=false)
{
    if(!(widthCm>1.&&depthCm>1.&&heightCm>1.))return 0.;
    const double footprint=std::max(widthCm,depthCm);
    // Never create a false walkable obstacle from decorative moss-covered
    // stone: centimetre-scale pieces only, source proportions preserved.
    if(role==Role::Moss)return std::min({.70,35./footprint,10./heightCm});
    const double base=role==Role::Fern?(core?.92+.18*pocket:.76+.22*pocket):(core?.88:.70);
    const double variation=role==Role::Fern?(core?.16:.28):(core?.26:.43);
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
