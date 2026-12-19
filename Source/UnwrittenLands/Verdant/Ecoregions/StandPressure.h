#pragma once
#include "Community.h"
#include "../Terra/Woodland.h"

namespace Verdant::Ecoregions::Regional
{
// Explicit opt-in by a NEW population recipe only. The owning generator
// supplies its separate scatter stream and all existing admission tests.
// No camera, weather, placed canopy or presentation presets at this stage.
inline constexpr unsigned Revision=1;
struct Stand
{
    double Enclosure,Open,Pioneer,Lee,Evergreen;
    double Mature,Fallen;
};

inline std::optional<Stand> Pressure(const Terra::Valley::World& W,double X,double Y,
    const Terra::Valley::Site& S,const Community& C)
{
    using Coast::Ramp;
    using Detail::Clamp;
    if (C.HasMeasuredCanopy || !Detail::ValidSite(S)) return {};
    const auto L=Terra::Woodland::At(W,X,Y);
    if (!L) return {};
    const bool Mixed=W.Digest==CoveSelection::Wildwood.Digest;
    const bool Crest=W.Digest==CoveSelection::Ridge.Digest;
    if (!Mixed && !Crest && W.Digest!=CoveSelection::Corrie.Digest) return {};
    const double Gap=C.Weight(Family::Clearing)+C.Weight(Family::Meadow);
    const double Bare=C.Weight(Family::Alpine)+C.Weight(Family::Marsh)+
        C.Weight(Family::Dune)+C.Weight(Family::RockyCoast);
    const double Lee=Clamp(.44*L->Shelter+.25*C.Shelter+.19*L->Pocket+.12*L->Bench);
    const double Depth=Ramp(.08,.56,L->SoilDepthM);
    const double Hollow=Depth*(.46*L->WetHollow+.34*L->Pocket+.20*Lee);
    const double Rib=Clamp(.50*C.Exposure+.32*L->ExposedRoot+.18*S.Bedrock);
    const double Damage=Clamp(.60*C.Disturbance+.65*C.Weight(Family::Storm));
    const double Nursery=Clamp(.46*L->Bench+.34*Lee+.20*L->Pocket);
    const double Forest=Clamp(.55*C.Density+.45*C.Closure);
    const double Fringe=Ramp(.12,.56,Nursery)*(1.-.65*Rib);
    const double Open=Clamp(Gap+Bare+(Mixed || Crest ? 0. : .76*(1.-Fringe)));
    const double Hold=Mixed ? .74*Forest+.31*Depth+.28*Hollow :
        Crest ? .69*Forest+.32*Lee+.24*Damage+.22*C.Weight(Family::Young) :
        (.25+.85*Forest)*Fringe;
    const double Evergreen=Mixed ? .78*C.Conifer*(1.-.63*Depth) :
        Crest ? .45+.51*C.Conifer+.24*Rib-.26*C.Wetwood : C.Conifer+.22*Rib;
    return Stand{Clamp(Hold*(1.-.51*Bare)),Open,
        Clamp(C.Pioneer+.36*Damage+.32*C.Weight(Family::Young)),Lee,Clamp(Evergreen),
        Clamp((C.Age+.38*Depth*(Mixed ? 1. : .38))*(1.-.81*Damage)*(1.-Open)),
        Clamp((Mixed ? C.Age*Depth : Damage*(.54+.46*Rib))*(.45+.55*C.Deadwood)*(1.-Open))};
}

}
