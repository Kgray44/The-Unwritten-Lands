#pragma once
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace Verdant::Lantern::Rules
{
// This is a presentation-only key; no caller writes world RNG or physics.
constexpr std::uint64_t Mix(std::uint64_t Key)
{
    Key=(Key^(Key>>30))*0xbf58476d1ce4e5b9ull;
    Key=(Key^(Key>>27))*0x94d049bb133111ebull;
    return Key^(Key>>31);
}
constexpr std::uint64_t Key(std::int32_t X,std::int32_t Y,std::uint32_t Role)
{ return (std::uint64_t(std::uint32_t(X))<<32)^std::uint32_t(Y)^(std::uint64_t(Role)<<16); }
constexpr bool Control(int Seed,std::uint32_t Digest,int Forest,int Bank,std::uint32_t Producer=0x54530107u)
{ return Seed==204 && Digest==0x845b1ddbu && Forest==2 && Bank==0 && Producer==0x54530107u; }
constexpr bool CanSave(bool Comparison) { return !Comparison; }
constexpr double UniformCover(double X,double Y,double Z)
{ return std::min({X,Y,Z}); }
// Deterministic visual-only patch admission. Moisture and sheltered terrain
// support understory; exclude the measured water/channel-distance buffer and exposed steep rock.
constexpr double Unit(std::uint64_t Key) { return double(Mix(Key)>>11)/9007199254740992.; }
constexpr double FernChance(double Moisture,double Exposure,double Bedrock,double Slope,double Channel,double Water)
{
    if (Slope>.40 || Channel<2. || Water<2. || Bedrock>.75) return 0.;
    return std::clamp(.023+.28*Moisture*(1.-.66*Exposure)*(1.-Bedrock),0.,.24);
}
constexpr unsigned FernPatchSize(std::uint64_t Key) { return 3u+unsigned(Mix(Key)%4ull); }
// Dense but habitat-limited living understory. Preserve clearings and water
// channels, use a second presentation-only probability, never world RNG.
constexpr double LivingFernChance(double Moisture,double Exposure,double Bedrock,double Slope,double Channel,double Water)
{
    if(Slope>.52 || Channel<2. || Water<2. || Bedrock>.75)return 0.;
    return std::clamp(.10+.82*Moisture*(1.-.75*Exposure)*(1.-Bedrock),0.,.66);
}
constexpr unsigned LivingFernPatchSize(std::uint64_t Key){return 9u+unsigned(Mix(Key)%8ull);}
constexpr double BloomChance(double Moisture,double Exposure,double Bedrock,double Slope,double Channel,double Water)
{
    if(Slope>.42 || Channel<2. || Water<2. || Bedrock>.6 || Exposure<.25)return 0.;
    return std::clamp(.22*Exposure*(1.-Bedrock)*(.3+.7*Moisture),0.,.2);
}
// Coverage overlay never participates in canonical generation or grazing.
// Each one-metre signed cell has one possible visual root, strictly inside it.
// Keep a stable salt and hard resident tile budget, independent of traversal.
inline constexpr unsigned CoverTileSide=12, CoverTileBudget=72;
enum class CoverRole : unsigned char { Grass,Fern,Bloom };
constexpr double CoverJitter(std::uint64_t key) {return .18+.64*Unit(key);}
constexpr std::uint64_t CoverKey(int x,int y,unsigned seed)
{return Mix(Key(x,y,0xC0A3u)^Mix(seed+0x8679149a2ddull));}
constexpr double CoverChance(double moisture,double exposure,double bedrock,double slope,
                             double channel,double water,double shade,double pocket)
{
    if(!(moisture>=0. && moisture<=1. && exposure>=0. && exposure<=1. &&
         bedrock>=0. && bedrock<.72 && slope>=0. && slope<=.48 && channel>=2.8 &&
         water>=2.8 && shade>=0. && shade<=1. && pocket>=0. && pocket<=1.))return 0.;
    const double soil=1.-bedrock;
    // Coherent pockets make irregular meadows, not a uniform lawn. Moist
    // shade supports forest floor plants; sunny openings stay interrupted.
    const double richness=(.24+.43*moisture+.21*shade)*soil;
    const double shelter=.75+.25*shade-.20*exposure;
    return std::clamp(richness*shelter*(.12+1.36*pocket),0.,.78);
}
constexpr CoverRole CoverSpecies(double moisture,double exposure,double shade,double roll)
{
    const double bloom=.10*(1.-shade)*exposure*(.3+.7*moisture);
    const double fern=.70*moisture*(.28+.72*shade)*(1.-.48*exposure);
    if(roll<bloom)return CoverRole::Bloom;
    if(roll<bloom+fern)return CoverRole::Fern;
    return CoverRole::Grass;
}

constexpr double PebbleChance(double Bedrock,double Slope,double Channel,double Water)
{
    if (Slope>.48 || Channel<1.5 || Water<1.5) return 0.;
    return std::clamp(.12+.42*Bedrock,0.,.54);
}
constexpr unsigned PebblePatchSize(std::uint64_t Key) { return 2u+unsigned(Mix(Key)%4ull); }
constexpr double PebbleDiameterCm(std::uint64_t Key) { return 5.+10.*Unit(Key); }
constexpr bool RockAspect(double X,double Y,double Z)
{ const double Min=std::min({X,Y,Z}),Max=std::max({X,Y,Z}); return Min>0. && Max/Min<=2.; }
}
