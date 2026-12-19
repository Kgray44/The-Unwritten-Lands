#pragma once
#include "BankRead.h"

namespace Verdant::Biosphere::Woodland::FreshBank
{
// Presentation hint for the original SM_Marram only. Construct after the
// entire bank passed live contact, water and display checks. No row changes,
// new grass, material writes, per-view decisions or changes to the tile cache.
class GrassTaper
{
    static constexpr unsigned Limit=64;
    struct Root {double X,Y,Radius;};
    std::array<Root,Limit> Roots{};
    unsigned Count{},Seed{},Producer{},Digest{};
    std::uint64_t Token{},Snapshot{};
    GrassTaper()=default;
public:
    // Same immutable ticket as Reader. A failed, partial, stale or too large
    // set leaves the entire meadow unchanged. Never apply the first N rows.
    static std::optional<GrassTaper> Build(const World& w,const Canopy& canopy,std::uint64_t token,
        const Reader& plan,std::size_t registered,std::uint64_t acceptedIds)
    {
        const auto count=plan.Count(w,canopy,token);
        if (!count || *count!=registered || !registered || registered>Limit) return {};
        GrassTaper out;
        std::uint64_t ids=14695981039346656037ull;
        for (std::size_t k=0;k<registered;++k)
        {
            const auto row=plan.Get(w,canopy,token,k);
            if (!row) return {};
            const auto& b=row->Plant;
            const auto* art=Arbor::Wetland::Find(b.Code);
            if (!art || !(b.Size>=art->MinScale && b.Size<=art->MaxScale &&
                b.RadiusM==b.Size*art->TiltedRadiusM && b.RadiusM>0. && b.RadiusM<1.)) return {};
            ids=((ids^b.Id)*1099511628211ull^b.Code)*1099511628211ull;
            out.Roots[out.Count++]={b.X,b.Y,b.RadiusM};
        }
        if (ids!=acceptedIds) return {};
        out.Token=token;
        out.Seed=w.Field.Seed;
        out.Producer=w.Producer;
        out.Digest=w.Digest;
        out.Snapshot=canopy.Snapshot();
        return out;
    }

    struct Adjustment
    {
        double HeightScale;
        double ShiftAlongUpCm;
    };

    // Evaluate once on a copy of a seated, unmodified transform. x/y are the
    // island-metre pivot before taper. Apply the shift to location along the
    // original unit up vector in centimetres. Width, bearing and tilt stay fixed.
    // Query every neighbour across tile boundaries. Shade never compounds.
    std::optional<Adjustment> At(const World& w,const Canopy& canopy,std::uint64_t token,
                               double x,double y,double originalHeightScale) const
    {
        if (!Token || Token!=token || Seed!=w.Field.Seed || Producer!=w.Producer ||
            Digest!=w.Digest || !canopy.Current(w) || Snapshot!=canopy.Snapshot() ||
            !(std::abs(x)<512. && std::abs(y)<512. && originalHeightScale>0. &&
              std::isfinite(originalHeightScale))) return {};
        double shade=0.;
        for (unsigned k=0;k<Count;++k)
        {
            const auto& r=Roots[k];
            const double dx=x-r.X,dy=y-r.Y,d2=dx*dx+dy*dy;
            // Keep some low blades under each crown. The transition spans
            // roughly one clump, fading before the next unoccupied metre.
            const double edge=r.Radius+.70;
            if (d2>=edge*edge) continue;
            shade=std::max(shade,1.-Coast::Ramp(.58*r.Radius,edge,std::sqrt(d2)));
        }
        const double height=originalHeightScale*(1.-.53*shade);
        // Location + Up*(-6 cm)*HeightScale is invariant, including on slopes.
        return Adjustment{height,6.*(height-originalHeightScale)};
    }
};
}
