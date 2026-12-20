#pragma once
#include "DistrictPreview.h"

namespace Verdant::Ecoregions::District::Preview
{
// Exact unit fractions from the existing north-up 4 m raster. No class
// substitution, palette, smoothing across the coast or change to Missed.
struct Portions
{
    std::array<unsigned,FamilyCount> Counts{};
    unsigned Land=0,River=0,Sea=0;

    double Fraction(Family F) const
    {
        return F<Family::Count ? Counts[unsigned(F)]/16. : 0.;
    }
};

inline std::optional<Portions> Composition(const Result& R,unsigned Pixel)
{
    if (R.Fine.size()!=SurveyCount || R.Cells.size()!=Side*Side || Pixel>=R.Cells.size()) return {};
    const auto& CellInfo=R.Cells[Pixel];
    Portions Out;
    const unsigned Start=4*(Pixel/Side)*SurveySide+4*(Pixel%Side);
    for (unsigned I=0;I<16;++I)
    {
        const auto Code=R.Fine[Start+SurveySide*(I/4)+I%4];
        if (Code>NonLand) return {};
        if (Code==NonLand) continue;
        ++Out.Land;
        ++Out.Counts[Code];
    }
    if (CellInfo.Land!=Out.Land || CellInfo.River>16-Out.Land) return {};
    const auto Max=std::max_element(Out.Counts.begin(),Out.Counts.end());
    const unsigned Lead=Out.Land ? unsigned(Max-Out.Counts.begin()) : NonLand;
    if (*Max!=CellInfo.Votes || Lead!=CellInfo.Dominant) return {};
    Out.River=CellInfo.River;
    Out.Sea=16-Out.Land-Out.River;
    return Out;
}

// Optional dry pass before Core applies relief, hydrography and final
// display transfer. The caller supplies linear RGB. Return no dry ink
// for sea or channel-only pixels, never a made-up neighbouring class.
using Linear=std::array<double,3>;
using Palette=std::array<Linear,FamilyCount>;
inline std::optional<Linear> DryMix(const Portions& P,const Palette& Colours)
{
    if (!P.Land || P.Land>16) return {};
    Linear Colour{};
    unsigned Total=0;
    for (unsigned I=0;I<FamilyCount;++I)
    {
        if (!P.Counts[I]) continue;
        if (P.Counts[I]>16) return {};
        Total+=P.Counts[I];
        for (unsigned J=0;J<3;++J)
        {
            const double C=Colours[I][J];
            if (!std::isfinite(C) || C<0.) return {};
            Colour[J]+=C*(double(P.Counts[I])/P.Land);
        }
    }
    if (Total!=P.Land) return {};
    return Colour;
}
}
