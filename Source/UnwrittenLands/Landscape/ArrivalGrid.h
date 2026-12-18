#pragma once

// A small central part of the same island grid is visited first. Indices
// are the original signed colony coordinates. No view or pawn input.
namespace Mosaic
{
struct ArrivalGrid
{
    int Half;
    constexpr int Near() const { return Half<8 ? Half : 8; }
    constexpr int Nearby() const { return 4*Near()*Near(); }
    constexpr int All() const { return 4*Half*Half; }
    constexpr int Turf() const { return All()<384 ? All() : 384; }

    struct Cell { int X,Y; };
    constexpr Cell Early(int I) const
    {
        return {I%(2*Near())-Near(),I/(2*Near())-Near()};
    }
    constexpr Cell Island(int I) const
    {
        // 149 is prime and greater than either supported side length.
        const int K=I*149%All();
        return {K%(2*Half)-Half,K/(2*Half)-Half};
    }
    constexpr bool IsEarly(Cell P) const
    {
        return P.X>=-Near() && P.X<Near() && P.Y>=-Near() && P.Y<Near();
    }
};
}
