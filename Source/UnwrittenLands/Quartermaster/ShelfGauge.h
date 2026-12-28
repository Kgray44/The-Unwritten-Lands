#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Quartermaster::ShelfGauge
{
// Distances in mm. Use the same scale and origin for drawing and aiming.
inline double PaperScale(double W,double H,double Half,double Deep)
{
    if (!std::isfinite(W) || !std::isfinite(H) || !std::isfinite(Half) || !std::isfinite(Deep) ||
        W<=60 || H<=108 || Half<=0 || Deep<=0 || Half>2000 || Deep>2000) return 0;
    const double Scale=std::min((W-60)/(2*Half),(H-108)/(2*Deep));
    return std::isfinite(Scale) ? Scale : 0.;
}
inline bool PaperPoint(double X,double Y,double W,double H,double Half,double Deep,double& Mark)
{
    const auto Scale=PaperScale(W,H,Half,Deep);
    if (!std::isfinite(X) || !std::isfinite(Y) || Scale<=0 ||
        std::abs(Y-(H*.5-15))>Deep*Scale || std::abs(X-W*.5)>Half*Scale) return false;
    Mark=std::clamp(std::round((X-W*.5)/Scale),-Half,Half);
    return true;
}
inline bool CentreClear(double Centre,double Radius,double Low,double High)
{
    // Same full millimetre separation as the automatic interval sampler.
    return std::isfinite(Centre) && std::isfinite(Radius) && std::isfinite(Low) && std::isfinite(High) &&
        std::abs(Centre)<=2000 && Radius>0 && Radius<=2000 && Low<High && Low>=-2000 && High<=2000 &&
        (Centre+Radius+1<=Low || Centre-Radius-1>=High);
}

// Set out the exact chord plus its allowance from one named edge.
// The result is only a candidate. Residents and site rules come next.
inline bool EndCentre(double Half,double Radius,std::uint64_t Need,bool FarEnd,double& Result)
{
    if (!std::isfinite(Half) || !std::isfinite(Radius) || !Need || Half<=0 || Half>2000 ||
        Radius<=0 || Radius>=Half || Need>4000 || double(Need)>2*(Half-Radius)) return false;
    const double FromRight=Half-double(Need)-Radius;
    Result=FarEnd ? FromRight : -FromRight;
    return true;
}

// Starting from a pencil mark, try the smallest displacement inside
// one already clipped interval. Physical admission remains with the site.
inline bool NearestCentre(double Original,double Low,double High,double Radius,double& Result)
{
    if (!std::isfinite(Original) || !std::isfinite(Low) || !std::isfinite(High) ||
        !std::isfinite(Radius) || std::abs(Original)>2000 || Low< -2000 || High>2000 ||
        Low>High || Radius<=0 || Radius>2000 || Low+Radius>High-Radius) return false;
    Result=std::clamp(Original,Low+Radius,High-Radius);
    return true;
}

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
