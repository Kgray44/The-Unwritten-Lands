#pragma once
#include "Understory.h"
#include "../../Performance/Perception/Channels.h"
#include <limits>

namespace Verdant::Biosphere
{
// Source adapters supply finite static distances in metres to the channel
// and optionally to sea. Positive on land. Dynamic depth is never an input.
struct Distances
{
    double Channel;
    std::optional<double> Coast;
};

// Fixed private comparison sites, independent of observers. The V03
// station looks up the reach, across the western edge of the ford tile.
enum class Window { Ford, Grove, Meadow };
inline Request TrialWindow(const Coast::Field& field,Window window)
{
    switch (window)
    {
        case Window::Ford: return {field,7,-2,-2,1,1};
        case Window::Grove: return {field,7,1,0,1,1};
        case Window::Meadow: return {field,7,4,0,1,1};
        default: return {};
    }
}

// Conservative channel radius used by the existing FWindwardStand::Floodplain.
// Only the nearest 5.8 m from the exclusion matter. During Prepare the
// farthest site lies one 4 m cell + (spread - inset) beyond the tile.
struct Bank
{
    struct Segment { double X,Y,U,V,Denom; };
    std::array<Segment,128> Local;
    int Count=0;
    static constexpr double Radius=4.35;
    static constexpr double Range=Radius+5.8;
    Request Bound{};
    bool Covers(const Request& r) const
    {
        return Bound.Valid() && r.Uses(Bound.Field) && Bound.X==r.X && Bound.Y==r.Y &&
            Bound.Recipe==r.Recipe && Bound.Library==r.Library && Bound.Profile==r.Profile;
    }
    bool Include(const Request& r,double x,double y,double a,double b)
    {
        if (!Bound.Profile) Bound=r;
        if (!Covers(r) || !std::isfinite(x+y+a+b)) return false;
        constexpr double halo=Range+CellM+Spread-Inset;
        if (std::max(x,a)<TileM*r.X-halo || std::min(x,a)>TileM*(r.X+1)+halo ||
            std::max(y,b)<TileM*r.Y-halo || std::min(y,b)>TileM*(r.Y+1)+halo) return true;
        if (Count==int(Local.size())) return false;
        const double u=a-x,v=b-y;
        Local[Count++]={x,y,u,v,std::max(1.e-9,u*u+v*v)};
        return true;
    }
    double Distance(double x,double y) const
    {
        double nearest=Range*Range;
        for (int i=0;i<Count;++i)
        {
            const auto& s=Local[i];
            const double u=x-s.X,v=y-s.Y;
            const double t=Sat((u*s.U+v*s.V)/s.Denom);
            const double dx=u-t*s.U,dy=v-t*s.V;
            nearest=std::min(nearest,dx*dx+dy*dy);
        }
        return std::sqrt(nearest)-Radius;
    }
};

inline bool TrialClear(double distance,double x,double y,double pad)
{
    return distance>pad && std::hypot(x+5.84,y+16.98)>=4.5+pad &&
           std::hypot(x-62.145,y-1.773)>=.65+pad;
}

// Stand is FWindwardStand (on the game thread) or immutable sampled inputs.
// Masks must include the closed pad against water, clearance for the ford,
// occupied turf, structures, authored scenery and earlier placements.
// Unavailable masks defer the tile instead of guessing dry, unoccupied land.
template<class Stand,class Masks>
struct Landscape
{
    const Stand& Scene;
    const Masks& Limits;

    bool Covers(const Request& r) const { return r.Uses(Scene.Field) && Limits.Covers(r); }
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
constexpr Key TileStage=LocalId(0,0,255);
inline bool Matches(const Request& r,const Unwritten::Perception::FToken& prepared,
                    const Unwritten::Perception::FToken& current)
{
    const auto& region=prepared.Id;
    const auto& recipe=region.Recipe;
    return r.Valid() && prepared==current && prepared.Epoch && prepared.Serial &&
        prepared.Channel==Unwritten::Perception::EChannel::Prepared &&
        region.X==r.X && region.Y==r.Y && region.LocalId==TileStage &&
        recipe.Seed==r.Field.Seed && recipe.Version==r.Recipe &&
        recipe.Radius==r.Field.Radius && recipe.Relief==r.Field.Relief &&
        recipe.Assets==r.Library;
}

// The stored ticket travels with the worker output. Never attach a fresh
// ticket at submission time, even when two tiles have the same counts.
class Prepared
{
    Request Input{};
    Unwritten::Perception::FToken Ticket{};
    Tile Result{};
public:
    template<class Snapshot>
    Status Build(const Request& r,const Unwritten::Perception::FToken& ticket,const Snapshot& land)
    {
        static_assert(requires {land.Covers(r);}, "Prepared inputs must validate their terrain snapshot");
        Result.Mix={};
        if (!Matches(r,ticket,ticket)) return Status::Unsupported;
        Input=r;
        Ticket=ticket;
        return Prepare(r,land,Result);
    }
    const Tile* Resolve(const Unwritten::Perception::FToken& current) const
    {
        return Result.Mix.Revision==1 && Matches(Input,Ticket,current) ? &Result : nullptr;
    }
};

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
