#pragma once
#include "../Contracts.h"
#include "Landscape.h"
#include "Engine/StaticMesh.h"
#include <type_traits>

namespace Verdant::Biosphere
{
// Private, opt-in comparison. Keep the original arrays and indices intact.
// No registration, actor, mesh load, new tick, collision, save or global.
enum class Outcome { Inactive, Inputs, Capacity, Survey, Contact, Library, Offered };
struct Observation
{
    Outcome State=Outcome::Inactive;
    int Proposed{}, Offered{};
    double MaxRain{}, MaxWetness{}, ElapsedMs{};
    HerbMix Accepted{};
};

template<class Stand>
struct TrialMasks
{
    const Stand& Scene;
    struct Root { double X,Y,Radius; };
    TArray<Root> Retained;
    Bank Channel;
    explicit TrialMasks(const Stand& s):Scene(s) {}
    bool Covers(const Request& r) const { return Channel.Covers(r); }
    bool Current() const
    {
        const auto* a=Scene.Owner.Get();
        return a && a->Ready && a->WorldId.IsValid() && a->WorldId==Scene.World &&
            a->Digest==Scene.Digest && a->AuthoredRevision==Scene.Revision;
    }

    std::optional<Distances> DistancesAt(double x,double y) const
    {
        return Distances{Channel.Distance(x,y),{}};
    }
    std::optional<bool> Clear(double x,double y,double pad) const
    {
        if (!TrialClear(Channel.Distance(x,y),x,y,pad)) return false;
        for (const Root& root:Retained)
        {
            const double dx=x-root.X,dy=y-root.Y,r=root.Radius+pad;
            if (dx*dx+dy*dy<r*r) return false;
        }
        return true;
    }
    // Disposable comparison only. Production supplies Core's actual reader.
    std::optional<bool> Removed(Key) const { return false; }

    bool Index(const Request& r,int floorIndex)
    {
        FVector prev=Scene.Origin.InverseTransformPosition(Scene.Course[0])*.01;
        for (int k=1;k<Scene.Course.Num();++k)
        {
            const FVector next=Scene.Origin.InverseTransformPosition(Scene.Course[k])*.01;
            if (!Channel.Include(r,prev.X,prev.Y,next.X,next.Y)) return false;
            prev=next;
        }
        // The last two Landscape slots are Wrack and Scarp. Arch/Stack
        // are offshore and cannot occur inside these cleared windows.
        constexpr int total=int(std::extent_v<decltype(Scene.Plants)>);
        if (floorIndex+SpeciesCount+4!=total) return false;
        for (int k=floorIndex;k<total;++k)
        {
            if (k>=floorIndex+SpeciesCount && k<total-2) continue;
            if (Scene.Plants[k].Num()>8192) return false;
            for (const FTransform& t:Scene.Plants[k])
            {
                const FVector v=t.GetLocation()*.01;
                if (FMath::Abs(v.X-(r.X+.5)*TileM)>16. || FMath::Abs(v.Y-(r.Y+.5)*TileM)>16.) continue;
                if (t.ContainsNaN() || Retained.Num()>=2048) return false;
                const FVector scale=t.GetScale3D().GetAbs();
                const double radius=k==total-1 ? std::hypot(1.61*scale.X,.96*scale.Y)+.17 :
                    k==total-2 ? .93*scale.X : scale.X*(k-floorIndex==int(Herb::Shale) ?
                    .50 : Library[k-floorIndex].Space);
                Retained.Add(Root{v.X,v.Y,radius});
            }
        }
        return true;
    }
};

inline FTransform Pose(const Plant& p)
{
    const FVector up=FVector(-p.East,-p.North,1.).GetSafeNormal();
    const auto rotation=FRotationMatrix::MakeFromZX(up,FRotator(0.,p.YawDegrees,0.).Vector()).ToQuat();
    return FTransform(rotation,FVector(100.*p.X,100.*p.Y,100.*p.Z),FVector(p.Scale,p.Scale,p.Height));
}

// Shared validation for disposable and ordinary batches. Dynamic water
// is a final safety check only, never a random input or placement key.
template<class Stand>
std::optional<Outcome> CheckStockPlant(const Stand& scene,int floorIndex,const Request& r,
                                       const FRegion& region,const Plant& p,Observation& result)
{
    const auto* island=scene.Owner.Get();
    if (!island) return Outcome::Inputs;
    const auto site=Sample(*island,FVector2D(p.X,p.Y));
    if (!site.IsSet() || site->Water.Body!=Confluence::EBody::Dry || site->Water.DepthM!=0. ||
        site->Water.DischargeM3s.IsSet() || !FMath::IsFinite(site->Water.BedM) ||
        FMath::Abs(site->LocalM.Z-scene.Ground(p.X,p.Y))>.002 ||
        !(site->Water.Wetness>=0. && site->Water.Wetness<=1. &&
          site->Water.Rain>=0. && site->Water.Rain<=1.)) return Outcome::Contact;
    result.MaxRain=FMath::Max(result.MaxRain,site->Water.Rain);
    result.MaxWetness=FMath::Max(result.MaxWetness,site->Water.Wetness);
    const int kind=int(p.Kind);
    auto* mesh=scene.ArtFor(floorIndex+kind);
    const FString species(ANSI_TO_TCHAR(Library[kind].Name));
    const FString path=FString::Printf(TEXT("/Game/UnwrittenLands/Landscape/SM_%s.SM_%s"),*species,*species);
    if (!mesh || mesh->IsCompiling() || mesh->GetPathName()!=path) return Outcome::Library;
    FAsset asset;
    asset.Species=FName(*species);
    asset.Variant=mesh->GetFName();
    asset.LicenseRecord=FName(TEXT("Tools/Landscape/Flora.py"));
    asset.Mesh=asset.Fallback=FSoftObjectPath(mesh);
    asset.Revision=r.Library;
    asset.BoundsCm=mesh->GetBoundingBox();
    FCandidate c;
    c.RegionKey=region;
    c.Cell=FIntPoint(int((p.Id>>8)&65535)-32768,int((p.Id>>24)&65535)-32768);
    c.Stage=uint32(p.Id>>40);
    c.Ordinal=uint32(p.Id&255);
    c.RuleRevision=r.Profile;
    c.AssetRevision=r.Library;
    c.Species=asset.Species;
    c.Variant=asset.Variant;
    c.IslandCm=Pose(p);
    c.RadiusM=p.Pad;
    c.Suitability=p.Suitability;
    if (!EligibleDecoration(c,*site,asset)) return Outcome::Contact;
    return {};
}

// Call exactly once on an admitted stand at the end of StrandPass, before
// DetailPass, with Living::Floor. Core first clears the tile + 10 m halo
// (edits, structures, traversal, sensitive scenery, support and water).
template<class Stand>
Observation Preview(Stand& scene,int floorIndex,Window window,bool cleared)
{
    Observation result;
    if (!IsInGameThread() || !cleared) return result;
    const double start=FPlatformTime::Seconds();
    auto finish=[&](Outcome state){
        result.State=state;
        result.ElapsedMs=1000.*(FPlatformTime::Seconds()-start);
        return result;
    };
    TrialMasks<Stand> masks(scene);
    if (!masks.Current() || floorIndex<0 || floorIndex>=int(std::extent_v<decltype(scene.Plants)>))
        return finish(Outcome::Inputs);
    const auto* island=scene.Owner.Get();
    const FRegion region=Region(*island);
    if (island->GetNetMode()!=NM_Standalone || region.RecipeVersion!=7 ||
        region.Seed!=1166 || region.RadiusM!=512.f || region.ReliefM!=84.f ||
        region.TerrainDigest!=0x84a44bd3u || island->GrassCover<=0. || scene.ClumpCover<=0. ||
        scene.Course.Num()<2 || scene.Course.Num()>2048) return finish(Outcome::Inputs);
    const Request r=TrialWindow({uint32(region.Seed),region.RadiusM,region.ReliefM},window);
    if (!r.Valid() || !r.Uses(scene.Field)) return finish(Outcome::Inputs);
    if (!masks.Index(r,floorIndex)) return finish(Outcome::Capacity);
    Tile tile;
    if (Prepare(r,Landscape{scene,masks},tile)!=Status::Ready) return finish(Outcome::Survey);
    result.Proposed=tile.Count;

    // Reject the entire comparison on unexpected live water or changed bed.
    // Sample uses Confluence::AtReach. Rain and wetness are observations
    // only; the existing Landscape MIDs own the response.
    for (const Plant& p:tile.Plants())
    {
        if (const auto error=CheckStockPlant(scene,floorIndex,r,region,p,result)) return finish(*error);
    }
    if (!masks.Current() || Region(*island)!=region ||
        !Offer(tile,[&](Herb kind,int count){return scene.Plants[floorIndex+int(kind)].Num()+count<=8192;},
            [&](const Plant& p){scene.Plants[floorIndex+int(p.Kind)].Add(Pose(p));}))
        return finish(Outcome::Capacity);
    result.Offered=tile.Count;
    result.Accepted=tile.Mix;
    return finish(Outcome::Offered);
}
}
