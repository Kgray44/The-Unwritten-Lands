#pragma once
#include "../CoastLandform.h"
#include "../Compass/Creation.h"
#include <array>
#include <charconv>
#include <string_view>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

namespace CompassNative::IslandCreation
{
// Sampling the existing Genesis terrain; not a new generator, live-map scan,
// foliage layout, physical landing test or additional world law.
constexpr int Side=17;
struct Sketch {
    std::array<int,Side*Side> HeightCm{};
    std::uint64_t Signature=0;
    int LandCells=0,MinCm=0,MaxCm=0;
};
inline bool Valid(const Compass::Creation::IslandRecipe& R)
{
    return R.Version>=1&&R.Version<=Coast::LatestRecipe&&R.ForestVersion==0&&R.BankEdition==0&&
        std::isfinite(R.RadiusM)&&std::isfinite(R.ReliefM)&&std::floor(R.RadiusM)==R.RadiusM&&std::floor(R.ReliefM)==R.ReliefM&&
        R.RadiusM>=256&&R.RadiusM<=1024&&R.ReliefM>=10&&R.ReliefM<=150;
}
inline std::optional<Sketch> Sample(const Compass::Creation::IslandRecipe& R)
{
    if(!Valid(R))return std::nullopt;
    Coast::Field F{std::uint32_t(R.Seed),R.RadiusM,R.ReliefM};Sketch S;
    S.MinCm=std::numeric_limits<int>::max();S.MaxCm=std::numeric_limits<int>::min();
    // Signature identifies actual displayed sample and all admitted recipe fields.
    // This is NOT the native terrain digest from the full signed 257x257 grid.
    std::uint64_t H=14695981039346656037ull;
    auto Hash=[&](std::uint32_t V){for(int I=0;I<4;++I){H^=(V>>(I*8))&255u;H*=1099511628211ull;}};
    Hash(std::uint32_t(R.Seed));Hash(std::uint32_t(R.Version));Hash(std::uint32_t(R.RadiusM));Hash(std::uint32_t(R.ReliefM));
    // For a north-up display, +X is north, +Y east as in the field bearings.
    for(int Row=0;Row<Side;++Row)for(int Col=0;Col<Side;++Col){
        const double X=R.RadiusM*(1.-2.*Row/(Side-1)),Y=R.RadiusM*(2.*Col/(Side-1)-1.);
        const double Hm=Coast::TerrainHeight(F,R.Version,X,Y);
        if(!std::isfinite(Hm)||std::abs(Hm)>1000.)return std::nullopt;
        const int Cm=int(std::round(Hm*100.));S.HeightCm[Row*Side+Col]=Cm;
        S.MinCm=std::min(S.MinCm,Cm);S.MaxCm=std::max(S.MaxCm,Cm);S.LandCells+=Cm>0;Hash(std::uint32_t(Cm));
    }
    S.Signature=H;if(!S.Signature||S.HeightCm[(Side*Side)/2]<=0)return std::nullopt;
    return S;
}
inline Compass::Creation::IslandRecipe Preset(int Index,Compass::Creation::IslandRecipe Current)
{
    // Only the two actual admitted generation controls change; seed, version,
    // and independent forest/art rules never get silently rewritten.
    if(Index==0){Current.RadiusM=256;Current.ReliefM=40;}
    else if(Index==1){Current.RadiusM=512;Current.ReliefM=84;}
    else if(Index==2){Current.RadiusM=768;Current.ReliefM=120;}
    return Current;
}
inline std::optional<std::int32_t> ParseSeed(std::string_view Text)
{
    Text=Compass::Units::Trim(Text);if(Text.empty()||Text.size()>11)return std::nullopt;
    if(Text.front()=='+'){Text.remove_prefix(1);if(Text.empty()||Text.front()=='-'||Text.front()=='+')return std::nullopt;}
    std::int32_t Value=0;const auto R=std::from_chars(Text.data(),Text.data()+Text.size(),Value);
    if(Text.empty()||R.ec!=std::errc{}||R.ptr!=Text.data()+Text.size())return std::nullopt;
    return Value;
}
inline bool ExactRecipe(const Compass::Creation::IslandRecipe& A,const Compass::Creation::IslandRecipe& B){return A==B;}
}
