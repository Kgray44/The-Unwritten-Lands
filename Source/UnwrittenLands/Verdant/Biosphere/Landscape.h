#pragma once
#include "Understory.h"
#include "../../Performance/Perception/Channels.h"

namespace Verdant::Biosphere
{
// Source adapters supply finite static distances in metres to the channel
// and optionally to sea. Positive on land. Dynamic depth is never an input.
struct Distances
{
    double Channel;
    std::optional<double> Coast;
};

// Stand is FWindwardStand (on the game thread) or immutable sampled inputs.
// Masks must include the closed pad against water, clearance for the ford,
// occupied turf, structures, authored scenery and earlier placements.
// Unavailable masks defer the tile instead of guessing dry, unoccupied land.
template<class Stand,class Masks>
struct Landscape
{
    const Stand& Scene;
    const Masks& Limits;

    bool Current() const { return Limits.Current(); }
    double Ground(double x,double y) const
    {
        const double z=Scene.Ground(x,y);
        return z<=-99. ? std::numeric_limits<double>::quiet_NaN() : z;
    }
    Site Read(double x,double y) const
    {
        const auto edges=Limits.DistancesAt(x,y);
        if (!edges) return {};
        double nearRoot;
        const double crowns=Scene.Cover(x,y,nearRoot);
        const double z=Ground(x,y);
        const double e=Ground(x+1.,y),w=Ground(x-1.,y),n=Ground(x,y+1.),s=Ground(x,y-1.);
        return Windward(Scene.Field,x,y,z,(e-w)*.5,(n-s)*.5,e+w+n+s-4.*z,
                        crowns,edges->Channel,edges->Coast);
    }
    std::optional<bool> Clear(double x,double y,double pad) const
    {
        double nearRoot;
        Scene.Cover(x,y,nearRoot);
        if (!std::isfinite(nearRoot)) return {};
        if (nearRoot<pad+.25 || Scene.OnStone(x,y,pad) ||
            Scene.Floodplain(x,y,Ground(x,y))) return false;
        return Limits.Clear(x,y,pad);
    }
    std::optional<bool> Removed(Key id) const { return Limits.Removed(id); }
};

// Reuse O02 recipe fields and O11's independent prepared channel. The
// legacy terrain queue only supports v1-3. Never cast v7 into a v3 job.
// Core binds the world GUID to the epoch and supplies the live ticket.
inline bool Matches(const Request& r,const Unwritten::Perception::FToken& prepared,
                    const Unwritten::Perception::FToken& current)
{
    const auto& region=prepared.Id;
    const auto& recipe=region.Recipe;
    return r.Valid() && prepared==current && prepared.Epoch && prepared.Serial &&
        prepared.Channel==Unwritten::Perception::EChannel::Prepared &&
        region.X==r.X && region.Y==r.Y && region.LocalId==LocalId(0,0,255) &&
        recipe.Seed==r.Field.Seed && recipe.Version==r.Recipe &&
        recipe.Radius==r.Field.Radius && recipe.Relief==r.Field.Relief &&
        recipe.Assets==r.Library;
}

// Only a successful tile has a habitat mix. Keep that mix and the placements
// intact when local detail is deferred. Reject the entire submission if an
// existing group cannot fit it, never take the first N in job finish order.
template<class CanFit,class Append>
bool Offer(const Tile& t,const CanFit& fits,const Append& append)
{
    if (t.Mix.Revision!=1) return false;
    for (int k=0;k<SpeciesCount;++k)
        if (t.Mix.Counts[k] && !fits(Herb(k),t.Mix.Counts[k])) return false;
    for (const auto& p:t.Plants()) append(p);
    return true;
}
}
