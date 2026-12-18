#pragma once
#include <array>
#include <cmath>

// Proposed Core collision input. Deliberately inert until installed on the
// server and both clients. Local coordinates in decimetres before uniform
// scaling. X is the through-axis, +Z is up from mean sea level. Each row
// is the intersection of ten planes, with diagonals left unnormalized.
namespace Mosaic
{
struct ReefPrism
{
    int MinX,MaxX,MinY,MaxY,MinSum,MaxSum,MinDiff,MaxDiff,Bottom,Top;

    constexpr bool Contains(double x,double y,double z) const
    {
        return x>=MinX && x<=MaxX && y>=MinY && y<=MaxY &&
            x+y>=MinSum && x+y<=MaxSum && x-y>=MinDiff && x-y<=MaxDiff &&
            z>=Bottom && z<=Top;
    }
};

// Two piers clipped at the shoulder plus one continuous inclined-bed crown.
// Conservative at the jagged toe. The hollow opening remains clear.
inline constexpr std::array<ReefPrism,7> ArchPrisms{{
    {-76,80,-167,-22,-209,2,1,201,-377,0},
    {-76,80,-167,-26,-209,2,1,201,0,60},
    {-52,49,-142,-44,-172,-28,21,162,60,129},
    {-77,82,26,166,-11,206,-190,6,-377,0},
    {-77,82,26,166,-5,206,-190,6,0,60},
    {-58,49,40,156,26,172,-177,-23,60,153},
    {-41,41,-100,100,-109,109,-116,95,64,142}
}};
inline constexpr std::array<ReefPrism,2> StackPrisms{{
    {-83,77,-105,43,-139,79,-59,135,-377,60},
    {-74,83,-39,118,-66,146,-139,66,-378,178}
}};

// Lower bound on static air/draft room. Actual hull intervals must include
// rotation, paddles, passengers, squat and motion over the whole sweep.
struct ReefPassage
{
    double HalfWidthM,TopM;
    bool Fits(double halfBeam,double aboveWater,double draft,double highSurface,
              double lowSurface,double highestBed,double margin) const
    {
        if (!(halfBeam>0. && aboveWater>=0. && draft>0. && highSurface>=lowSurface &&
              lowSurface>=highestBed && margin>0.) ||
            !std::isfinite(halfBeam+aboveWater+draft+highSurface+lowSurface+highestBed+margin)) return false;
        return halfBeam+margin<HalfWidthM && highSurface+aboveWater+margin<TopM &&
               highestBed+margin+draft<lowSurface;
    }
};
inline constexpr ReefPassage Opening(double scale) { return {2.2*scale,6.4*scale}; }
}
