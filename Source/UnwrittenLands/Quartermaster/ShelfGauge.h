#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Quartermaster::ShelfGauge
{
// Project each of the four actual corners on the long axis of the
// support. Keep an entire end strip clear, including neighbouring loads.
// Coordinates are millimetres relative to centre, not mesh dimensions.
struct Ends
{
    double Half=0,First=0,Last=0;
    std::uint32_t Pieces=0;
    bool Blocked=false;

    explicit Ends(double HalfMm):Half(HalfMm),First(HalfMm),Last(-HalfMm)
    {
        Blocked=!std::isfinite(Half) || Half<=0 || Half>2000;
    }
    bool ValidState() const
    {
        return !Blocked && std::isfinite(Half) && Half>0 && Half<=2000 &&
            std::isfinite(First) && std::isfinite(Last) && Pieces<=96 &&
            First>=-Half && First<=Half && Last>=-Half && Last<=Half &&
            (Pieces ? First<Last : (First==Half && Last==-Half));
    }
    bool Add(double Low,double High)
    {
        if (!ValidState() || !std::isfinite(Low) || !std::isfinite(High) || Low>=High ||
            Low < -Half || High>Half || Pieces>=96)
        {
            Blocked=true;
            return false;
        }
        First=std::min(First,Low);
        Last=std::max(Last,High);
        ++Pieces;
        return true;
    }
    double Gap(bool FarEnd) const
    {
        if (!ValidState()) return 0;
        return FarEnd ? Half-Last : Half+First;
    }
    std::uint32_t Clear(bool FarEnd) const
    {
        // A display rounded up must never authorize an overhang.
        return static_cast<std::uint32_t>(std::floor(Gap(FarEnd)));
    }
    bool Enough(std::uint64_t Need,bool FarEnd) const
    {
        return ValidState() && Pieces && Need && Need<=Clear(FarEnd);
    }
    bool BetterEnd() const {return Gap(true)>Gap(false);}
};
}
