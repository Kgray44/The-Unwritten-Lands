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
constexpr bool RockAspect(double X,double Y,double Z)
{ const double Min=std::min({X,Y,Z}),Max=std::max({X,Y,Z}); return Min>0. && Max/Min<=2.; }
}
