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
constexpr double FernChance(double Moisture,double Exposure,double Soil,double Bedrock,double Slope,double Channel,double Water)
{
    if (Slope>.40 || Channel<2. || Water<2. || Bedrock>.75) return 0.;
    // Native signed 254 Dense station was moist, deep soil, nearly flat,
    // yet visually sparse. Increase actual frond coverage specifically
    // where the canonical habitat supports it; exposed rock stays open.
    const double Fertile=Moisture*(1.-.66*Exposure)*(1.-Bedrock)*(.4+.6*Soil);
    const double ShelteredWet=std::max(0.,Moisture-.48)*(1.-Exposure)*(1.-Bedrock)*Soil;
    return std::clamp(.025+.55*Fertile+.40*ShelteredWet,0.,.48);
}
constexpr unsigned FernPatchSize(std::uint64_t Key) { return 4u+unsigned(Mix(Key)%5ull); }
constexpr double PebbleChance(double Bedrock,double Slope,double Channel,double Water)
{
    if (Slope>.48 || Channel<1.5 || Water<1.5) return 0.;
    return std::clamp(.12+.42*Bedrock,0.,.54);
}
constexpr unsigned PebblePatchSize(std::uint64_t Key) { return 2u+unsigned(Mix(Key)%4ull); }
constexpr double PebbleDiameterCm(std::uint64_t Key) { return 5.+10.*Unit(Key); }
constexpr double BranchChance(double Moisture,double Exposure,double Slope,double Channel,double Water)
{
    if (Slope>.42 || Channel<2. || Water<2.) return 0.;
    return std::clamp(.025+.12*(1.-Exposure)*(.6+.4*Moisture),0.,.145);
}
constexpr unsigned BranchPatchSize(std::uint64_t Key) { return 1u+unsigned(Mix(Key)%3ull); }
constexpr double TwigFitScale(double StockLength,double InstanceScale,double ScanLength)
{ return StockLength>0. && InstanceScale>0. && ScanLength>0. ? StockLength*InstanceScale/ScanLength : 0.; }
constexpr bool RockAspect(double X,double Y,double Z)
{ const double Min=std::min({X,Y,Z}),Max=std::max({X,Y,Z}); return Min>0. && Max/Min<=2.; }
}
