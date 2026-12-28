#pragma once
#include <cstdint>
#include <cmath>

// A chalk line in millimetres, independent of a world or a supply.
// The long run sets the slope. The short half of a saltbox is steeper.
namespace Artisan::RoofLines
{
using Unit=std::uint64_t;
struct Pitch { Unit Rise,Run; };
inline constexpr Pitch Slopes[]{{12,31},{1,4},{1,3},{1,2},{2,3},{3,4},{1,1},{4,3}};
inline std::uint8_t Drag(std::uint8_t Original,double Lift)
{
    if (Original>=8 || !std::isfinite(Lift)) return Original;
    // Shallowest first, keeping the studio pitch at its saved index.
    constexpr std::uint8_t Sorted[]{1,2,0,3,4,5,6,7};
    int Slot=0;
    while (Sorted[Slot]!=Original) ++Slot;
    if (Lift>0.)
    {
        while (Lift>=8. && Slot<7) {++Slot;Lift-=16.;}
    }
    else
    {
        while (Lift<=-8. && Slot>0) {--Slot;Lift+=16.;}
    }
    return Sorted[Slot];
}
// Loose wood is a straightedge here. No cord entitlement or work order.
struct Reach
{
    double Along=0,Up=0,Length=0;
    bool Valid() const {return std::isfinite(Along) && std::isfinite(Up) && std::isfinite(Length) && Along>0. && Up>0. && Length>0.;}
};
inline Reach Rafter(double Run,unsigned Index)
{
    if (Index>=8 || !std::isfinite(Run) || Run<5. || Run>3700.) return {};
    const auto S=Slopes[Index];
    const double Rise=Run*double(S.Rise)/double(S.Run);
    return {Run,Rise,std::hypot(Run,Rise)};
}
inline Unit LongestRun(Unit Sound,unsigned Index)
{
    if (!Sound || Sound>1000000 || Index>=8) return 0;
    const auto S=Slopes[Index];
    Unit Low=0,High=Sound+1;
    while (High-Low>1)
    {
        const Unit Mid=(High+Low)/2;
        if (Mid*Mid*(S.Rise*S.Rise+S.Run*S.Run)>Sound*Sound*S.Run*S.Run) High=Mid;
        else Low=Mid;
    }
    return Low;
}
struct Profile
{
    Unit Width=0,Left=0,Right=0,Height=0,Denominator=0;
    // All three ordinates have the same denominator. Round only lengths
    // consumed by the stock ledger, never the shape shown to the player.
    // Public draft fields can be stale or malformed. Match the bounded
    // rational shape before any arithmetic; only exact generated profiles
    // are usable, never arbitrary caller-controlled ledger quantities.
    bool Valid() const
    {
        if (Width<30 || Width>2000) return false;
        for (const auto S:Slopes)
            for (Unit Long=1;Long<=2;++Long)
                if (Left==Width*S.Run && Right==Long*Width*S.Run &&
                    Height==Long*Width*S.Rise && Denominator==(Long+1)*S.Run)
                    return true;
        return false;
    }
    double Ridge() const {return Valid() ? double(Left)/Denominator : 0.;}
    double Rise() const {return Valid() ? double(Height)/Denominator : 0.;}
    bool Clear(Unit Radius) const
    {
        return Valid() && Radius && Radius<Width &&
            Left>Radius*Denominator && Height>Radius*Denominator;
    }
    Unit Leg(bool First) const
    {
        if (!Valid()) return 0;
        const Unit X=First ? Left : Right;
        const Unit D=X*X+Height*Height;
        Unit Low=0,High=Width*3;
        while (High-Low>1)
        {
            const Unit Mid=(Low+High)/2,T=Mid*Denominator;
            if (T*T>=D) High=Mid;
            else Low=Mid;
        }
        return High;
    }
};
inline Profile Outline(Unit Width,bool Offset,unsigned Index)
{
    if (Width<30 || Width>2000 || Index>=8) return {};
    const auto S=Slopes[Index];
    const Unit Long=Offset ? 2 : 1;
    return {Width,Width*S.Run,Long*Width*S.Run,Long*Width*S.Rise,(Long+1)*S.Run};
}
}
