#pragma once
#include "../../Hydrology/WaterQuery.h"
#include "Landscape.h"

namespace Verdant::Biosphere
{
// One explicit, bounded comparison per stand before the detail flush.
// Keep the original arrays and offsets intact. No registration, actor,
// mesh load, new tick, collision, save, command-line flag or global state.
enum class Window { Ford, Grove, Meadow };

struct Observation
{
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
    bool Current() const
    {
        const auto* a=Scene.Owner.Get();
        return a && a->Ready && a->WorldId.IsValid() && a->WorldId==Scene.World &&
            a->Digest==Scene.Digest && a->AuthoredRevision==Scene.Revision;
    }

    std::optional<Distances> DistancesAt(double x,double y) const
    {
        // Conservative static Landscape floodplain radius; no transient
        // wet edge, drift, time, camera, or client settings in the seed.
        double nearest=64.;
        const FVector here(x,y,0.);
        for (int k=1;k<Scene.Course.Num();++k)
        {
            const FVector a=Scene.Origin.InverseTransformPosition(Scene.Course[k-1])*.01;
            const FVector b=Scene.Origin.InverseTransformPosition(Scene.Course[k])*.01;
            const FVector d=b-a;
            if (a.ContainsNaN() || b.ContainsNaN()) return {};
            const double u=FMath::Clamp(((x-a.X)*d.X+(y-a.Y)*d.Y)/FMath::Max(1.e-9,d.SizeSquared2D()),0.,1.);
            nearest=FMath::Min(nearest,FVector::Dist2D(here,a+d*u)-4.35);
        }
        return Distances{nearest,{}};
    }

    std::optional<bool> Clear(double x,double y,double pad) const
    {
        const auto distances=DistancesAt(x,y);
        if (!distances) return {};
        if (distances->Channel<=pad || std::hypot(x+5.84,y+16.98)<4.5+pad ||
            std::hypot(x-62.145,y-1.773)<.65+pad) return false;
        for (const Root& root:Retained)
            if (std::hypot(x-root.X,y-root.Y)<root.Radius+pad) return false;
        return true;
    }
    // Only for Core's cleared, disposable comparison with no authored or
    // persistent deltas. A saved world must supply its own actual reader.
    std::optional<bool> Removed(Key) const { return false; }
};

// Call once on the game thread at the end of StrandPass, before DetailPass,
// with Living::Floor. Core must first clear this entire tile plus the 10 m
// halo (edits, structures, traversal, sensitive scenery, support and water).
template<class Stand>
Observation Preview(Stand& scene,int floorIndex,Window window,bool cleared)
{
    Observation result;
    if (!IsInGameThread() || !cleared || floorIndex<0 ||
        floorIndex>int(UE_ARRAY_COUNT(scene.Plants))-SpeciesCount) return result;
    const double start=FPlatformTime::Seconds();
    TrialMasks<Stand> masks{scene,{}};
    if (!masks.Current()) return result;
    const auto* island=scene.Owner.Get();
    if (island->GetNetMode()!=NM_Standalone || island->Recipe.Version!=7 ||
        scene.Field.Seed!=1166 || scene.Field.Radius!=512. || scene.Field.Relief!=84. ||
        scene.Digest!=0x84a44bd3u || island->GrassCover<=0. || scene.ClumpCover<=0. ||
        scene.Course.Num()<2 || scene.Course.Num()>2048) return result;
    Request r{scene.Field,7,0,0,1,1};
    switch (window)
    {
        case Window::Ford: r.X=-1;r.Y=-2;break;
        case Window::Grove: r.X=1;break;
        case Window::Meadow: r.X=4;break;
        default: return result;
    }
    for (int i=0;i<SpeciesCount;++i)
    {
        const auto& existing=scene.Plants[floorIndex+i];
        if (existing.Num()>8192) return result;
        for (const FTransform& transform:existing)
        {
            const FVector v=transform.GetLocation()*.01;
            if (FMath::Abs(v.X-(r.X+.5)*TileM)>16. || FMath::Abs(v.Y-(r.Y+.5)*TileM)>16.) continue;
            if (transform.ContainsNaN() || masks.Retained.Num()>=2048) return result;
            masks.Retained.Add({v.X,v.Y,Library[i].Space*transform.GetMaximumAxisScale()});
        }
    }
    Tile tile;
    if (Prepare(r,Landscape{scene,masks},tile)!=Status::Ready) return result;
    result.Proposed=tile.Count;
    // Reject the whole preview on an unexpected wet contact or bed mismatch.
    // Rain and wetness are evidence only; existing MIDs own the response.
    for (const Plant& p:tile.Plants())
    {
        const FVector point=scene.Origin.TransformPosition(FVector(p.X*100.,p.Y*100.,0.));
        const auto water=Confluence::At(*island,point);
        if (water.Body!=Confluence::EBody::Dry || water.DepthM!=0. ||
            water.World!=scene.World || !FMath::IsFinite(water.BedM) ||
            !(water.Wetness>=0. && water.Wetness<=1. && water.Rain>=0. && water.Rain<=1.)) return result;
        const double bed=scene.Origin.InverseTransformPosition(FVector(point.X,point.Y,water.BedM*100.)).Z*.01;
        if (FMath::Abs(bed-scene.Ground(p.X,p.Y))>.002) return result;
        result.MaxRain=FMath::Max(result.MaxRain,water.Rain);
        result.MaxWetness=FMath::Max(result.MaxWetness,water.Wetness);
    }
    if (!masks.Current() || !Offer(tile,[&](Herb kind,int count){
        const int index=floorIndex+int(kind);
        return scene.ArtFor(index) && scene.Plants[index].Num()+count<=8192;
    },[&](const Plant& p){
        const FVector up=FVector(-p.East,-p.North,1.).GetSafeNormal();
        const auto rotation=FRotationMatrix::MakeFromZX(up,FRotator(0.,p.YawDegrees,0.).Vector()).ToQuat();
        scene.Plants[floorIndex+int(p.Kind)].Emplace(rotation,
            FVector(100.*p.X,100.*p.Y,100.*p.Z),FVector(p.Scale,p.Scale,p.Height));
    })) return result;
    result.Offered=tile.Count;
    result.Accepted=tile.Mix;
    result.ElapsedMs=1000.*(FPlatformTime::Seconds()-start);
    return result;
}
}
