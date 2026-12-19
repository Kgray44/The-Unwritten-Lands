#pragma once
#include <array>
#include <cstdint>

namespace Verdant::Ecoregions
{
inline constexpr std::uint32_t Revision=1;

enum class Family : std::uint8_t
{
    OldGrowth, Hardwood, Mixed, Young, Mossy, Meadow, Clearing, Riparian,
    Marsh, Mountain, Subalpine, Alpine, Dune, RockyCoast, CoastalWood, Storm, Count
};
inline constexpr unsigned FamilyCount=unsigned(Family::Count);

// Percentages. Species shares conditional on a tree being suitable.
// Pioneer = early birch/aspen, Wetwood = alder/willow. No asset or occupancy decisions here.
struct Profile
{
    std::uint8_t Conifer,Hardwood,Pioneer,Wetwood;
    std::uint8_t Age,Density,Closure,Shrub,Grass,TuftHeight,Litter,Deadwood,Moss;
    constexpr bool Valid() const
    {
        return Conifer+Hardwood+Pioneer+Wetwood==100 && Age<=100 && Density<=100 &&
            Closure<=100 && Shrub<=100 && Grass<=100 && TuftHeight<=100 &&
            Litter<=100 && Deadwood<=100 && Moss<=100;
    }
};

// Regional normals, independent of live weather. Treeline is compressed to
// the relief of the playable island. Wind vector points downwind.
struct Climate
{
    float OffsetC,Rainfall,WindX,WindY,Storminess,TreelineM;
    constexpr bool Valid() const
    {
        const float Length2=WindX*WindX+WindY*WindY;
        return OffsetC>=-15 && OffsetC<=15 && Rainfall>=0 && Rainfall<=1 &&
            Length2>=.99f && Length2<=1.01f && Storminess>=0 && Storminess<=1 &&
            TreelineM>=25 && TreelineM<=160;
    }
};

struct Profiles
{
    Climate Wildwood{1.f,.65f,-.8f,.6f,.28f,86.f};
    Climate Corrie{-3.6f,.82f,0.f,-1.f,.54f,54.f};
    Climate Ridge{-1.3f,.43f,-.6f,-.8f,.84f,67.f};
    std::array<Profile,FamilyCount> Rows{{
        //   species       age density closure shrub grass tuft litter wood moss
        {89, 7, 3, 1,     98, 88, 92, 26,  6, 21, 96, 86, 78}, // old growth
        { 9,78,11, 2,     75, 78, 82, 47, 14, 34, 98, 46, 39}, // hardwood
        {45,39,13, 3,     62, 75, 69, 57, 24, 42, 82, 52, 54}, // mixed
        {19,13,64, 4,     15, 96, 78, 96, 36, 68, 45, 43, 23}, // young
        {61,20, 7,12,     84, 81, 86, 55,  8, 26, 77, 81,100}, // mossy
        { 8,24,60, 8,     23,  3,  3, 16,100, 96, 12,  4,  9}, // meadow
        {23,26,46, 5,     31, 18, 26, 70, 72, 77, 54, 36, 36}, // clearing
        {10,20, 9,61,     65, 68, 65, 91, 48, 82, 68, 76, 77}, // riparian
        { 2, 4, 6,88,     32,  8, 12, 60, 94,100, 42, 39, 85}, // marsh
        {72, 8,19, 1,     69, 54, 44, 38, 21, 31, 51, 46, 36}, // mountain
        {94, 1, 5, 0,     59, 44, 35, 71, 28, 20, 43, 45, 55}, // subalpine
        {96, 0, 4, 0,     12,  0,  0, 14, 39, 10,  4,  3, 28}, // alpine
        {39,15,42, 4,     10,  0,  0, 12, 58, 63,  3,  6,  1}, // dune
        {70, 5,24, 1,     26,  0,  0,  7,  9, 13,  4,  9, 14}, // rocky coast
        {58,14,23, 5,     52, 60, 57, 82, 37, 49, 61, 58, 48}, // coastal wood
        {41,22,34, 3,     48, 29, 32, 64, 46, 73, 87,100, 34}  // storm
    }};
    constexpr Profile& operator[](Family F) { return Rows[unsigned(F)]; }
    constexpr bool Valid() const
    {
        for (const auto& Row:Rows) if (!Row.Valid()) return false;
        return Wildwood.Valid() && Corrie.Valid() && Ridge.Valid();
    }
};
inline constexpr Profiles Defaults{};
static_assert(Defaults.Valid());
}
