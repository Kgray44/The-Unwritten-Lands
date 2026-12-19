#pragma once
#include "RegionalContact.h"
#include "UplandTicket.h"
#include "../Contracts.h"

namespace Verdant::Biosphere::Regional
{
// Read-only game-thread bridge. Core supplies the retained ValleyWorld
// and a frozen, versioned mask. Do not keep this reference across unload.
// On a worker, use the same interface with an immutable bed snapshot.
template<class Masks>
struct FValleyOwner
{
    const AIsland& Island;
    const FRegion Expected;
    const Masks& Exclusions;
    bool Current(const Ticket& t) const
    {
        if (!IsInGameThread() || !t.Valid() || !Island.Ready || Region(Island)!=Expected) return false;
        const auto& id=Expected.World;
        return t.World==std::array<std::uint32_t,4>{id.A,id.B,id.C,id.D} &&
            t.Terrain==Expected.TerrainDigest && t.Tile.Recipe==Expected.RecipeVersion &&
            t.Tile.Field.Seed==uint32(Expected.Seed) && t.Tile.Field.Radius==Expected.RadiusM &&
            t.Tile.Field.Relief==Expected.ReliefM && Exclusions.Current(t);
    }
    bool Covers(const Ticket& t,int halo) const {return Exclusions.Covers(t,halo);}
    std::optional<bool> Removed(Key id) const {return Exclusions.Removed(id);}
    std::optional<bool> Clear(double x,double y,double r) const {return Exclusions.Clear(x,y,r);}
    std::optional<bool> Support(const Tree& p) const {return Exclusions.Support(p);}

    double Ground(double x,double y) const
    {
        double cm=0.;
        if (!IsInGameThread() ||
            !Island.FloorAt(Island.GetActorTransform().TransformPosition(FVector(x*100.,y*100.,0.)),cm) ||
            !std::isfinite(cm)) return std::numeric_limits<double>::quiet_NaN();
        return cm*.01;
    }
    // Only call on a resolved proposal. Check the same ticket once more
    // immediately before the owner's single batched commit.
    template<class Root>
    Admission CheckLive(const Ticket& t,const Root& p) const
    {
        if (!Current(t)) return Admission::Stale;
        return Check(p,[&](double x,double y)->std::optional<Contact>{
            const auto site=Sample(Island,FVector2D(x,y));
            if (!site.IsSet() || site->RegionKey!=Expected || !(site->GroundNormal.Z>0.)) return {};
            const auto& q=site->Water;
            if (q.World!=Expected.World || !std::isfinite(q.BedM) ||
                !(q.Wetness>=0. && q.Wetness<=1. && q.Rain>=0. && q.Rain<=1.)) return {};
            const double grade=site->GroundNormal.Size2D()/site->GroundNormal.Z;
            return Contact{site->LocalM.Z,grade,q.Body==Confluence::EBody::Dry &&
                q.DepthM==0. && !q.DischargeM3s.IsSet()};
        });
    }
};

// Use Arbor's FStandGroup::Descriptor() for this code. The owner must
// still call Group.Matches against the site and actual registered proxy.
// Decorative forms pass nullptr to Matches. They never acquire a body.
inline TOptional<FCandidate> TrunkCandidate(const FRegion& region,const Tree& p,const FAsset& asset)
{
    const auto* form=LibraryTree::Find(p.Form);
    if (!form || form->Intent!=p.Intent || p.Intent==Collision::RequiresAuthority ||
        region.RecipeVersion!=8 || !region.World.IsValid() || !asset.Revision ||
        asset.Species!=FName(UTF8_TO_TCHAR(form->Species)) ||
        asset.Variant!=FName(UTF8_TO_TCHAR(form->Variant)) ||
        asset.Intent!=(p.Intent==Collision::ExistingProxy ? EIntent::ExistingProxy : EIntent::Decorative)) return {};
    FCandidate c;
    c.RegionKey=region;
    c.Cell=FIntPoint(p.I,p.J);
    c.Stage=uint32(p.Id>>40);
    c.Ordinal=uint32(p.Id&255);
    c.RuleRevision=Revision;
    c.AssetRevision=asset.Revision;
    c.Species=asset.Species;
    c.Variant=asset.Variant;
    c.IslandCm=FTransform(FRotator(0.,p.Yaw,0.).Quaternion(),
        FVector(100.*p.X,100.*p.Y,100.*p.Z),FVector(p.Scale));
    c.RadiusM=p.Root;
    c.Suitability=p.Score;
    return c;
}

// The original opening still uses the three-argument overload. This
// overload is reserved for the independently resolved Uplands extension.
inline TOptional<FCandidate> TrunkCandidate(const FRegion& region,const Tree& p,const FAsset& asset,
                                           const Ticket& input)
{
    const auto& id=region.World;
    if (!Upland205(input) || !UplandPoint(p.X,p.Y) || p.Id!=TrunkId(p.I,p.J) ||
        input.World!=std::array<std::uint32_t,4>{id.A,id.B,id.C,id.D} || input.Terrain!=region.TerrainDigest ||
        region.Seed!=205 || region.AuthoredRevision!=1 || region.RadiusM!=512.f || region.ReliefM!=84.f)
        return {};
    auto candidate=TrunkCandidate(region,p,asset);
    if (candidate) candidate->RuleRevision=input.Rules;
    return candidate;
}
}
