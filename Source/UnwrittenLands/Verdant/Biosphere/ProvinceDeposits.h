#pragma once
#include "ProvinceFloor.h"
#include "../Ecoregions/DistrictResponse.h"

namespace Verdant::Biosphere::ForestTiles
{
// Presentation-only. Population and response continue reading raw FloorAt.
// No second application of District gains, no change to the alpha channel.
namespace Detail
{
template<class Source,class SiteType>
std::optional<Woodland::Floor> Present(const Source& src,const SiteType& p,const Woodland::Floor& f)
{
    namespace District=Verdant::Ecoregions::District;
    if (p.ElevationM<=0. || p.CoastM<=0. || p.BankM<=0.) return f;
    const auto s=District::At(p,District::Context{src.Chart.Affinity(p.X,p.Y)});
    const auto c=District::Sample(s);
    if (!c) return {};
    return District::Deposits(s,*c,f);
}
}

template<class Source,class Reader>
std::optional<Woodland::Floor> DepositAt(const Ticket& k,const Source& src,double x,double y,const Reader& read)
{
    if (!src.Current(k) || !(std::abs(x)<=1024. && std::abs(y)<=1024.)) return {};
    const auto p=src.Land.Sample(x,y);
    if (!p) return {};
    const auto raw=Detail::Read(k,*p,x,y,read);
    if (!raw) return {};
    const auto f=Detail::Present(src,*p,*raw);
    if (!src.Current(k)) return {};
    return f;
}

class DepositPatch final : private Patch
{
public:
    using Patch::Begin;
    using Patch::Cancel;
    using Patch::Ready;
    using Patch::TileX;
    using Patch::TileY;
    using Patch::Resolve;
    template<class Source,class Reader>
    bool Step(const Ticket& k,const Source& src,const Reader& read,unsigned budget)
    {
        return Advance(k,src,read,budget,[&](const auto& p,const Woodland::Floor& f)->std::optional<Pixel>
        {
            const auto out=Detail::Present(src,p,f);
            if (!out) return {};
            return Woodland::Channels(*out);
        });
    }
};
}
