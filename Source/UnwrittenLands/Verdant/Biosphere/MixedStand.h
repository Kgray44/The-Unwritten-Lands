#pragma once
#include "../../CoastField.h"
#include <cmath>

namespace Verdant::Biosphere
{
// Conditional private A2 palette on the two existing V02 disks. Stock
// means keep Core's pre-existing group. No planting, collision or new ID.
// Caller verifies reference world/digest, v7 and unchanged stock support.
// Input is the original local transform in metres, including its burial.
enum class MapleChoice { Stock, Vault, Reach };
struct MapleAnchor
{
    int I,J;                 // signed Island::Populate tree cell
    double X,Y,PivotZ,Scale;
    MapleChoice Form;
};
inline constexpr MapleAnchor MapleAnchors[]={
    {1,-2,5.8037,-5.6040,8.65894142,1.0927,MapleChoice::Vault},
    {9, 3,33.7223,12.3134,6.34248843,1.2251,MapleChoice::Reach}
};

inline MapleChoice ChooseMaple(const Coast::Field& field,double x,double y,double pivotZ,
                               double rollDeg,double scaleX,double scaleY,double scaleZ)
{
    if (field.Seed!=1166 || field.Radius!=512. || field.Relief!=84. ||
        !std::isfinite(x+y+pivotZ+rollDeg+scaleX+scaleY+scaleZ) ||
        std::abs(rollDeg)>3. || scaleZ<.78) return MapleChoice::Stock;
    for (const auto& a:MapleAnchors)
    {
        if (std::abs(x-a.X)>.001 || std::abs(y-a.Y)>.001 || std::abs(pivotZ-a.PivotZ)>.002 ||
            std::abs(scaleX-a.Scale)>.0001) continue;
        const auto roll=[&](int n){return Coast::Unit(field.Seed,a.I,a.J,16+n);};
        if (std::abs(rollDeg-6.*(roll(5)-.5))<.001 &&
            std::abs(scaleY-scaleX*(.83+.34*roll(6)))<.0001 &&
            std::abs(scaleZ-scaleX*(.78+.44*roll(7)))<.0001) return a.Form;
    }
    return MapleChoice::Stock;
}
}
