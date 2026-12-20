#pragma once
#include "ProvinceInk.h"
#include "ProvinceReceipt.h"

namespace WayfinderII
{
// Pure worker return. Keep the Chart and Ground in Core's original draft.
// Never regenerate from the seed or expose the full survey to Slate.
struct ProvincePreview
{
    ProvinceReceipt Receipt;
    ProvinceInk::Print Image;
    unsigned LandPercent=0;
};
template<class Ground>
bool SameProvince(const ProvinceReceipt& R,const Verdant::Province::Chart& Chart,
    const Ground& Land,std::uint32_t Version)
{
    return R.Valid() && Version==R.Version && R.ChartRevision==Verdant::Province::Revision &&
        R.Seed==Chart.Seed && Land.Valid() && Land.Seed()==Chart.Seed &&
        Chart.Signature()==R.Layout && Land.ChartSignature()==R.Layout && Land.Digest()==R.Ground;
}

template<class Ground,class Continue>
std::optional<ProvincePreview> MakePreview(const Verdant::Province::Chart& Chart,
    const Ground& Land,std::uint32_t Version,const Continue& Keep)
{
    if (!Version || !Keep()) return {};
    const auto Map=ProvinceInk::Survey::Read(Chart,Land,Keep);
    if (!Map || !Keep()) return {};
    const ProvinceReceipt R{Chart.Seed,Version,Verdant::Province::Revision,Map->Layout,Map->Terrain};
    if (!SameProvince(R,Chart,Land,Version)) return {};
    const auto Sky=ProvinceInk::Measure(*Map,Chart,Land,Keep);
    if (!Keep()) return {};
    auto Image=ProvinceInk::Paint(*Map,R.Layout,R.Ground,Sky ? &*Sky : nullptr,Keep);
    if (!Image || !Keep() || !SameProvince(R,Chart,Land,Version)) return {};
    constexpr unsigned All=Verdant::Ecoregions::District::SurveyCount;
    if (Map->Coverage.Land>All) return {};
    return ProvincePreview{R,std::move(*Image),(100u*Map->Coverage.Land+All/2)/All};
}
}
