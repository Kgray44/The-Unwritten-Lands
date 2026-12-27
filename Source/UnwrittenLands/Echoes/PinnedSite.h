#pragma once
#include "Reach.h"
#include <bit>

namespace Echoes
{
// Optional fields for the host's Continuum generation. No slot access,
// filesystem or second recovery path. The enclosing generation carries
// the full Bay and terrain identity. V1 retains even the approach heights.
template<class Writer>
void WriteSite(Writer& Out,const Site& S)
{
    Out.Put(1,1);
    for (auto N : {S.Past.Bay.World,S.Past.Bay.Site,S.Past.Bay.SiteVersion,S.Past.Machinery,
                   S.Past.Cottage,S.Past.CouplingSlot,S.ReachId,S.Feed,S.Tail,S.Recipe,S.Terrain})
        Out.Put(N);
    const auto Real=[&](double D){Out.Put(std::bit_cast<Key>(D));};
    const auto Position=[&](Point P){Real(P.X);Real(P.Y);Real(P.Z);};
    for (auto P : {S.Floor,S.Cottage,S.Wheel,S.Cut,S.Abutment}) Position(P);
    Out.Put(S.Risers,1);
    for (auto Z : S.Bed) Real(Z);
    for (const auto* Line : {&S.Path,&S.Approach})
    {
        Out.Put(Line->size(),4);
        for (const auto& P : *Line) Position(P);
    }
}

template<class Reader>
std::optional<Site> ReadSite(Reader& In,const History& Known,Key Terrain)
{
    if (In.Get(1)!=1) return {};
    for (auto Expected : {Known.Bay.World,Known.Bay.Site,Known.Bay.SiteVersion,
                          Known.Machinery,Known.Cottage,Known.CouplingSlot})
        if (In.Get()!=Expected) return {};
    Site S{};
    S.Past=Known;
    S.ReachId=In.Get(); S.Feed=In.Get(); S.Tail=In.Get(); S.Recipe=In.Get(); S.Terrain=In.Get();
    const auto Real=[&]{return std::bit_cast<double>(In.Get());};
    const auto Position=[&]{return Point{Real(),Real(),Real()};};
    for (auto* P : {&S.Floor,&S.Cottage,&S.Wheel,&S.Cut,&S.Abutment}) *P=Position();
    S.Risers=unsigned(In.Get(1));
    for (auto& Z : S.Bed) Z=Real();
    for (auto* Line : {&S.Path,&S.Approach})
    {
        const auto N=In.Get(4);
        if (!N || N>250) return {};
        for (Key I=0;I<N;++I) Line->push_back(Position());
    }
    if (!In.Good) return {};
    return Select(Region::Pinned,&S,Known,S.Recipe,Terrain,{},[](double,double){return Ground{};});
}
}
