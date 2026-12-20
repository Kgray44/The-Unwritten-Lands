#pragma once
#include <array>
#include <cmath>

namespace Verdant::Relics::NurseLog
{
// Direct read of the authored A33 triangles in mesh centimetres.
// All expected rail coordinates are exactly representable as floats.
// Adjacent cells share their cross edge regardless of vertex splits.
class KeelFaces
{
    struct Pair {unsigned First=0,Second=0;};
    std::array<Pair,40> Cells{};
    unsigned Count;
    bool Valid;
public:
    explicit KeelFaces(unsigned tier):Count(tier<4 ? 40u>>tier : 0),Valid(Count!=0) {}

    template<class Triangle>
    void Add(const Triangle& face)
    {
        if (!Valid) return;
        for (const auto& p:face) if (p.Z!= -3.) return;
        // Every underside face uses exactly three distinct corners of
        // one full-width cell. The shared diagonal must be interior.
        const double step=500./Count;
        unsigned lo=Count,hi=0;
        for (const auto& p:face)
        {
            if (!(p.X>=50. && p.X<=550. && std::abs(p.Y)==3.5)) {Valid=false;return;}
            const unsigned i=unsigned((p.X-50.)/step);
            if (50.+i*step!=p.X) {Valid=false;return;}
            if (i<lo) lo=i;
            if (i>hi) hi=i;
        }
        if (hi!=lo+1 || lo>=Count) {Valid=false;return;}
        unsigned mask=0;
        for (const auto& p:face)
        {
            const unsigned index=2u*unsigned(p.X>50.+lo*step)+unsigned(p.Y>0.);
            if (mask&(1u<<index)) {Valid=false;return;}
            mask|=1u<<index;
        }
        const auto& a=face[0];const auto& b=face[1];const auto& c=face[2];
        // Unreal's clockwise outward winding viewed from below.
        if ((b.X-a.X)*(c.Y-a.Y)<=(b.Y-a.Y)*(c.X-a.X)) {Valid=false;return;}
        auto& pair=Cells[lo];
        if (!pair.First) pair.First=mask;
        else if (!pair.Second) pair.Second=mask;
        else Valid=false;
    }
    bool Complete() const
    {
        if (!Valid) return false;
        for (unsigned i=0;i<Count;++i)
        {
            const auto a=Cells[i].First,b=Cells[i].Second;
            if ((a|b)!=15 || ((a&b)!=9 && (a&b)!=6)) return false;
        }
        return true;
    }
};
}
