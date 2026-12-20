#pragma once
#include "ForestTiles.h"
#include "../Terra/ProvinceUpper.h"

// Fresh, unchanged 1 m terrain only. Complements the fixed permissions
// from Core. No inferred flood level from ChannelM, BankM or design stage.
namespace Verdant::Biosphere::ForestTiles::Waterside
{
namespace U=Terra::Province::Upper;
using Land=Terra::Province::Ground;
inline constexpr double ReadbackM=.002; // maximum allowed registration error
struct Window
{
    Ticket Forest;
    U::Key Envelope;
    std::uint64_t Generation; // complete frozen physical and water snapshot
    double FreeboardM; // additional clearance set by the water owner
    bool operator==(const Window&) const=default;
    bool Matches(const Land& g) const
    {
        return Forest.Valid() && Generation && Forest.Seed==g.Seed() &&
            Forest.Layout==Envelope.Layout && Forest.Terrain==Envelope.Terrain &&
            Envelope.Matches(g) && FreeboardM>=0. && std::isfinite(FreeboardM);
    }
};

// Live(window) must certify the exact association of Forest.Water with
// Envelope.Water, including all reaches, the surface revision, occupancy,
// owner freeboard and physical generation. The two water IDs may be from
// different domains. Read rejects replaced faces and uncovered interiors.
template<class Read,class Live>
struct Coverage
{
    Window Bound;
    const Land& Ground;
    const Read& Face;
    const Live& Active;

    bool Current(const Ticket& k) const
    {
        return k==Bound.Forest && Bound.Matches(Ground) && Active(Bound)==true;
    }
    std::optional<U::Limit> Foot(const Ticket& k,double x,double y,double r) const
    {
        if (!Current(k) || !(r>0. && r<=8. && std::abs(x)+r<1024. && std::abs(y)+r<1024.)) return {};
        const auto current=[&](U::Key key){return key==Bound.Envelope && Current(k);};
        const auto found=U::Disc(Ground,Bound.Envelope,x,y,r,Face,current);
        if (!found || !found->Faces || !std::isfinite(found->GapM) || !Current(k)) return {};
        return found;
    }
};

// Fixed.Current and Fixed.Clear remain mandatory for every key and every
// registered pose. They retain the coast, bank, lane, rock, structure,
// art and original solid-body checks, including unmodified terrain over
// the entire root AND crown. Never wire a terrain-only opportunity probe.
template<class Water,class Fixed>
struct Claims
{
    const Water& Stage;
    const Fixed& Masks;
    static const Ticket& Forest(const Ticket& k){return k;}
    template<class LowerKey>
    static const Ticket& Forest(const LowerKey& k)
    {
        if constexpr (requires { k.Upper.Forest; }) return k.Upper.Forest;
        else return k.Forest;
    }
    template<class Key>
    bool Current(const Key& k) const
    {
        return k.Valid() && Stage.Current(Forest(k)) && Masks.Current(k)==true;
    }
private:
    template<class Key,class Request>
    std::optional<bool> Both(const Key& k,const Request& q,double x,double y,double radius) const
    {
        if (!Current(k)) return {};
        const std::optional<bool> fixed=Masks.Clear(k,q);
        if (!fixed) return {};
        const auto water=Stage.Foot(Forest(k),x,y,radius);
        if (!water) return {};
        const bool dry=water->Dry(Stage.Bound.Envelope,Stage.Bound.FreeboardM+ReadbackM+1.e-9);
        if (!Current(k)) return {};
        return *fixed && dry;
    }
public:
    std::optional<bool> Clear(const Ticket& k,const Query& q) const
    {
        const auto& a=q.Candidate;
        if (!(a.RootM>0. && q.HighWaterRadiusM>=a.HoldM()+WaterGapM)) return {};
        return Both(k,q,a.Tree.X,a.Tree.Y,q.HighWaterRadiusM);
    }
    // Both the thicket and tangent plant owners pass a Thickets::Shoot.
    // The lower sweep replaces the root as the larger water footprint.
    template<class Key,class Shoot>
    requires requires (const Shoot& s) { s.SweepM; s.HoldM(); s.Tree; }
    std::optional<bool> Clear(const Key& k,const Shoot& q) const
    {
        if (!(q.RootM>0. && q.SweepM>=q.RootM && q.HoldM()>=q.SweepM+GuardM)) return {};
        return Both(k,q,q.Tree.X,q.Tree.Y,q.HoldM()+WaterGapM);
    }
};
}
