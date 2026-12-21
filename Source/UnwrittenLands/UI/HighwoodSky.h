#pragma once

namespace FieldVideo
{
// Fixed values so menu, saved preferences and development captures agree.
inline constexpr float SkySteps[]={0.f,.0025f,.005f,.0075f,.010f,.015f,.020f,.025f,.035f,.050f,
                                   .10f,.25f,.30f,.35f,.40f,.45f,.50f};
inline constexpr int LastSky=int(sizeof(SkySteps)/sizeof(SkySteps[0]))-1;
inline constexpr int AdaptiveSky=LastSky+1;
inline constexpr float AdaptiveLimits[]={.025f,.015f,.0075f};
inline constexpr int LastAdaptive=AdaptiveSky+int(sizeof(AdaptiveLimits)/sizeof(AdaptiveLimits[0]))-1;
inline constexpr int FirstEye=LastAdaptive+1;
inline constexpr int LastEye=FirstEye+3;
inline constexpr int ForestAuto=LastEye+1;

// Keep earlier saved sky selections stable. Left from the reference now
// prefers exposure alone. The added-light studies are farther to the left.
constexpr int ShiftShade(int Value,int D)
{
    if (Value==0 && D<0) return ForestAuto;
    if (Value==ForestAuto) return D<0 ? FirstEye : 0;
    if (Value>=FirstEye)
    {
        if (D<0) return Value==LastEye ? LastAdaptive : Value+1;
        return Value==FirstEye ? ForestAuto : Value-1;
    }
    if (Value>=AdaptiveSky)
    {
        if (D<0) return Value==AdaptiveSky ? AdaptiveSky : Value-1;
        return Value==LastAdaptive ? LastEye : Value+1;
    }
    return D<0 ? Value-1 : (Value==LastSky ? LastSky : Value+1);
}
static_assert(ShiftShade(0,-1)==ForestAuto && ShiftShade(ForestAuto,1)==0);
static_assert(ShiftShade(ForestAuto,-1)==FirstEye && ShiftShade(FirstEye,1)==ForestAuto);
static_assert(ShiftShade(LastEye,-1)==LastAdaptive && ShiftShade(LastAdaptive,1)==LastEye);
}
