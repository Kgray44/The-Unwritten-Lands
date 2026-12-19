#pragma once
#include "Community.h"

namespace Verdant::Ecoregions
{
// Optional population and presentation study. Use only for a separately
// versioned fresh stand or a controlled presentation comparison. Never
// change saved populations or the signed control's survey selection.
inline constexpr unsigned StandPatternRevision=1;
inline std::optional<Community> Neighbourhood(const Terra::Valley::World& W,double X,double Y,
    const Terra::Valley::Site& S,std::optional<double> Canopy={},const Profiles& P=Defaults)
{
    if (!Detail::Accepts(W) || !Detail::ValidSite(S) || !P.Valid() ||
        (Canopy && !Detail::Fraction(*Canopy)) ||
        !(std::abs(X)<=Terra::Valley::Half && std::abs(Y)<=Terra::Valley::Half)) return {};
    // A 16 m diameter stand. Ground, climate and disturbance remain local.
    // Drop influence continuously over a cliff or an inlet. Neither the
    // active camera nor population and tile boundaries steer the support.
    struct Offset { double X,Y; };
    constexpr Offset Ring[]={{8.,0.},{-8.,0.},{0.,8.},{0.,-8.},
        {5.66,5.66},{-5.66,5.66},{5.66,-5.66},{-5.66,-5.66}};
    Community Nearby{};
    double Mass=0.;
    for (const auto& D:Ring)
    {
        const auto Site=W.At(X+D.X,Y+D.Y);
        if (!Site || !Detail::ValidSite(*Site)) continue;
        const double Weight=Coast::Ramp(0.,2.,Site->ElevationM)*
            (1.-Coast::Ramp(2.,6.,std::abs(S.ElevationM-Site->ElevationM)));
        if (!(Weight>0.)) continue;
        const auto N=Detail::Evaluate(W,X+D.X,Y+D.Y,*Site,std::nullopt,P);
        for (unsigned I=0;I<FamilyCount;++I) Nearby.Weights[I]+=float(Weight*N.Weights[I]);
        Mass+=Weight;
    }
    // Fade competition itself when only a fraction of the ring is land.
    for (float& V:Nearby.Weights) V/=float(std::max(4.,Mass));
    return Detail::Evaluate(W,X,Y,S,Canopy,P,&Nearby);
}
}
