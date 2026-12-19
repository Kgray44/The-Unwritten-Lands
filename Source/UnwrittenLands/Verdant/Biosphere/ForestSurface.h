#pragma once
#include "ForestTiles.h"
#include "../Province.h"
#include "../Terra/ProvinceGrid.h"
#include "../Ecoregions/District.h"

namespace Verdant::Biosphere::ForestTiles
{
namespace D=Verdant::Ecoregions::District;
static_assert((D::Revision==1 || D::Revision==2 || D::Revision==3) && Province::Revision==1 && Province::ExtentM==1024 &&
              Province::TileM==64 && Province::PitchM==1 && Terra::Province::Producer==0x54530201u);
static_assert(Terra::Province::Half==Province::ExtentM && Terra::Province::Span==Province::TileM);

// Land is the one frozen Ground (or the owner's final, refined contact
// view of it). Claims.Current also binds the final water, occupancy and
// ecological revisions. No permissive overload for a missing authority.
template<class Ground,class Rights>
struct Surface
{
    const Province::Chart& Chart;
    const Ground& Land;
    const Rights& Claims;
    bool Current(const Ticket& k) const
    {
        return k.Valid() && Land.Valid() && k.Layout==Land.ChartSignature() &&
            k.Seed==Chart.Seed && k.Layout==Chart.Signature() &&
            k.Seed==Land.Seed() && k.Terrain==Land.Digest() &&
            std::abs(Chart.Start.X)<=1024. && std::abs(Chart.Start.Y)<=1024. && Claims.Current(k);
    }
    std::optional<Site> Sample(double x,double y) const
    {
        const auto g=Land.Sample(x,y);
        if (!g || g->X!=x || g->Y!=y || !std::isfinite(g->ElevationM+g->BankM+g->CoastM)) return {};
        if (g->ElevationM<=0. || g->BankM<=WaterGapM || g->CoastM<=1.)
        {
            // A known non-forest cell, not a missing ecology query.
            Site s{};
            s.Open=1.;s.TreelineM=1.;
            return s;
        }
        const auto s=D::At(*g,D::Context{Chart.Affinity(x,y)});
        const auto c=D::Sample(s);
        if (!c) return {};
        const auto air=D::Normals(s);
        const auto h=D::Pressure(*c);
        return Site{g->ElevationM,g->Grade,g->CoastM,g->BankM,Detail::Unit(g->Soil),Detail::Unit(g->Bedrock),
            h.Moisture,Detail::Unit(g->Exposure),g->Solar,Detail::Unit(g->Drainage),c->Salt,air.TemperatureC,air.TreelineM,
            h.Enclosure,h.Open,h.Pioneer,h.Lee,h.Evergreen,h.Mature,h.Fallen,h.Density};
    }
    std::optional<Disk> Footprint(double x,double y,double r) const
    {
        const auto p=Land.Footprint(x,y,r);
        // Clipping an affine byte field on a diagonal can overshoot its
        // endpoint by roundoff. Keep the strict ticket and metric bounds.
        constexpr double epsilon=1.e-12;
        if (!p || !(p->MinSoil>=-epsilon && p->MinSoil<=1.+epsilon &&
            p->MaxBedrock>=-epsilon && p->MaxBedrock<=1.+epsilon)) return {};
        return Disk{p->ElevationM,p->MaxGrade,p->RiseM,p->DropM,Detail::Unit(p->MinSoil),
                    Detail::Unit(p->MaxBedrock),p->MinBankM,p->MinCoastM};
    }
    std::optional<bool> Clear(const Ticket& k,const Query& q) const
    {
        const auto& r=q.Candidate;
        if (std::hypot(Chart.Start.X-r.Tree.X,Chart.Start.Y-r.Tree.Y)<=8.+r.HoldM()) return false;
        return Claims.Clear(k,q);
    }
};
}
