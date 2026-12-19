#pragma once
#include "../Verdant/Ecoregions/Community.h"

namespace Living
{
// Dimensionless biases on leg impulse only. The active sole, not the
// camera or a plot label, supplies the local site. The weather owner still
// supplies all rain, wind, live pressure and the history of ground marks.
struct Yield
{
    float Stem=1.f,Blade=1.f,Frond=1.f;

    bool operator==(const Yield&) const=default;
};

inline Yield YieldAt(const Terra::Valley::World& Terrain,double X,double Y,double Z,float Wet,
                     const Verdant::Ecoregions::Profiles& Profiles=Verdant::Ecoregions::Defaults,
                     std::optional<double> Shade={})
{
    if (!(Wet>=0.f && Wet<=1.f && std::isfinite(Z))) return {};
    const auto Site=Terrain.At(X,Y);
    if (!Site || std::abs(Z-Site->ElevationM)>.32) return {};
    const auto C=Verdant::Ecoregions::Sample(Terrain,X,Y,*Site,Shade,Profiles);
    if (!C) return {};
    // Juvenile brush gives way, mature woody stems resist. Tall swards
    // follow the toe. Ferns part most on wet, soft woodland ground.
    // Mud is a long-term influence only. Dry boots never see a wet bias.
    return {1.10f+.19f*C->Shrub-.65f*C->Age,
            .70f+.61f*C->TuftHeight+.13f*C->Grass,
            .80f+.31f*C->Shelter+.38f*Wet*C->Mud};
}
}
