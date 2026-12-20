#pragma once

#include "WildTracks.h"
#include "WildShapes.h"
#include "LivingWilds.h"
#include "../Horizon.h"
#include "../Hydrology/WaterQuery.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"

namespace Wilds::Tracks
{
// Low relief only. A darker worn centre with a ragged rim, small toe
// marks and short cuttings on the soil. No plant placement or terrain edit.
inline void Draw(Skin& skin,const Sign& s,const Bed& plane)
{
    const auto soil=Pigment(0x483325),rim=Pigment(0x816443),dust=Pigment(0x634831);
    const auto stem=Pigment(0x868641),cut=Pigment(0xc6bb79);
    const FVector up=FVector(-plane.Along,-plane.Across,1.).GetSafeNormal();
    const auto point=[&](double x,double y,double h)
    {
        return FVector(x,y,plane.At(x,y)+h);
    };
    uint32 seed=s.Pattern;
    const auto pad=[&](double x,double y,double a,double b,int sides)
    {
        const int start=skin.P.Num();
        skin.Vertex(point(x,y,.15),up,soil);
        for (int j=0;j<sides;++j)
        {
            const double angle=2.*UE_DOUBLE_PI*j/sides;
            const double scale=.91+.14*Unit(++seed);
            const double dx=a*FMath::Cos(angle)*scale,dy=b*FMath::Sin(angle)*scale;
            skin.Vertex(point(x+.79*dx,y+.79*dy,.21),up,dust);
            skin.Vertex(point(x+dx,y+dy,.34),up,(seed&1)?rim:dust);
            skin.Vertex(point(x+1.12*dx,y+1.12*dy,-.13),up,dust);
            const int u=start+1+3*j,v=start+1+3*((j+1)%sides);
            skin.Tri.Append({start,v,u});
            skin.Quad(u,v,v+1,u+1);
            skin.Quad(u+1,v+1,v+2,u+2);
        }
    };
    for (const auto& paw:s.Paws)
    {
        pad(paw.X-.12*paw.Length,paw.Y,.82*paw.Length,paw.Width,11);
        for (int toe=-1;toe<=1;++toe)
            pad(paw.X+(toe?.77:.88)*paw.Length,paw.Y+.59*toe*paw.Width,
                paw.Length*.16,paw.Width*.23,6);
    }
    for (const auto& c:s.Stems)
    {
        FVector width=FVector(-c.DY,c.DX,0.).GetSafeNormal2D()*.21;
        width.Z=plane.At(width.X,width.Y);
        skin.Blade(point(c.X,c.Y,.19),point(c.X+c.DX,c.Y+c.DY,.26+.56*Unit(++seed)),width,stem,cut);
    }
}

inline UProceduralMeshComponent* Submit(ALivingWilds& owner,const AIsland& land,
                                      const FWildSite& resident,UMaterialInterface* material,bool audit)
{
    const auto sign=Impression(resident.Key,resident.FeedingSite);
    if (!sign || resident.Kind!=Rabbit || land.Recipe.ForestVersion!=2 || !land.Ready) return nullptr;
    const auto origin=resident.Origin;
    const auto forward=resident.Forward.GetSafeNormal2D();
    if (forward.IsNearlyZero() || forward.ContainsNaN()) return nullptr;
    const auto right=FVector::UpVector^forward;
    // The same host bed as rabbit foot contact. Confirm solid, dry support
    // across the entire footprint, with no stone or timber above it.
    const auto bed=Contact([&](double x,double y,double& z)
    {
        const FVector p=origin+forward*x+right*y;
        const auto water=Confluence::At(land,p);
        if (water.World!=land.WorldId || water.Body!=Confluence::EBody::Dry) return false;
        z=100.*water.BedM-origin.Z;
        if (!FMath::IsFinite(z) || FMath::Abs(z)>7.) return false;
        const FVector rise(0.,0.,12.);
        FHitResult hit;
        return land.GetWorld()->LineTraceSingleByObjectType(hit,p+rise,p-rise,
                   FCollisionObjectQueryParams(ECC_WorldStatic)) &&
               hit.GetActor()==&land && Cast<UGenesisTerrain>(hit.GetComponent()) &&
               FMath::Abs(hit.ImpactPoint.Z-origin.Z-z)<.15;
    });
    if (!bed) return nullptr;

    Skin skin;
    skin.Begin();
    Draw(skin,*sign,*bed);
    if (skin.P.Num()!=406 || skin.Tri.Num()!=608*3) return nullptr;
    auto* mesh=NewObject<UProceduralMeshComponent>(&owner,NAME_None,RF_Transient);
    mesh->SetCanEverAffectNavigation(false);
    mesh->SetMobility(EComponentMobility::Movable);
    mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    mesh->SetGenerateOverlapEvents(false);
    mesh->SetCastShadow(false);
    mesh->SetMaterial(0,material);
    mesh->SetupAttachment(owner.GetRootComponent());
    mesh->CreateMeshSection(0,skin.P,skin.Tri,skin.N,{},skin.Colors,{},false);
    mesh->RegisterComponent();
    mesh->SetWorldLocationAndRotation(origin,forward.Rotation());
    if (!mesh->IsRegistered())
    {
        mesh->DestroyComponent();
        return nullptr;
    }
    if (audit)
        UE_LOG(LogTemp,Display,TEXT("WILDS_SIGN key=%u animal=%u site=%llu pattern=%u digest=%08x xyz=%.3f,%.3f,%.3f vertices=%d generation=%llu mesh=%u"),
            resident.Key,sign->Animal,resident.FeedingSite,sign->Pattern,land.Digest,
            origin.X,origin.Y,origin.Z,skin.P.Num(),resident.ShelterGeneration,uint32(mesh->GetUniqueID()));
    return mesh;
}

// An editor-only presentation cache. The live host chooses the patch first.
// Build once by the food, even when the resident is inside. Never move the
// prints to follow the rabbit or keep them across withdrawal or reload.
struct LocalSign
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    uint64 Generation=0,Site=0;
    double Retry=0.;
    uint8 Attempts=0;

    void Clear()
    {
        if (auto* Old=Mesh.Get()) Old->DestroyComponent();
        *this={};
    }

    bool Due(const FWildSite& S,double RangeSq,double Now)
    {
        const bool Eligible=S.Kind==Rabbit && S.ShelterGeneration && S.FeedingSite &&
            S.FeedingSite==S.Den.Home.Id && S.Key==S.Den.Home.Key && RangeSq<=RetainCm*RetainCm;
        if (Generation && (!Eligible || Generation!=S.ShelterGeneration || Site!=S.FeedingSite)) Clear();
        if (!Eligible) return false;
        const bool Close=RangeSq<ShowCm*ShowCm;
        if (auto* Print=Mesh.Get())
        {
            if (Close!=Print->IsVisible()) Print->SetVisibility(Close);
            return false;
        }
        return Close && Attempts<4 && Now>=Retry;
    }

    bool Create(ALivingWilds& Owner,const AIsland& Land,const FWildSite& S,
                UMaterialInterface* Material,double Now,bool Audit)
    {
        Generation=S.ShelterGeneration;
        Site=S.FeedingSite;
        Mesh=Submit(Owner,Land,S,Material,Audit);
        if (Mesh.IsValid()) return true;
        Retry=Now+.25*double(1u<<Attempts);
        ++Attempts;
        if (Audit) UE_LOG(LogTemp,Display,TEXT("WILDS_SIGN_REJECT key=%u generation=%llu attempt=%d"),
            S.Key,Generation,int32(Attempts));
        return false;
    }
};

// Only on the requested eye photograph. A sightline to the feed anchor
// alone does not prove that the actual footprints and cuttings are there.
inline bool AtEye(const LocalSign& Patch,const FWildSite& S,ALivingWilds& Owner,
                  const APlayerController& PC,const FVector& Eye)
{
    auto* Mesh=Patch.Mesh.Get();
    if (!S.ShelterGeneration || Patch.Generation!=S.ShelterGeneration || !S.FeedingSite ||
        Patch.Site!=S.FeedingSite || S.FeedingSite!=S.Den.Home.Id || S.Key!=S.Den.Home.Key ||
        !IsValid(Mesh) || Mesh->GetOwner()!=&Owner || Mesh->GetWorld()!=Owner.GetWorld() ||
        !Mesh->IsRegistered() || !Mesh->IsVisible() || !Mesh->IsRenderStateCreated() ||
        Mesh->GetCollisionEnabled()!=ECollisionEnabled::NoCollision || !Owner.Palette ||
        !Owner.Palette->Surface || Mesh->GetMaterial(0)!=Owner.Palette->Surface.Get() ||
        Mesh->GetNumSections()!=1 || !Mesh->IsMeshSectionVisible(0) ||
        !Mesh->GetComponentLocation().Equals(S.Origin,.01) ||
        !Mesh->GetForwardVector().Equals(S.Forward.GetSafeNormal2D(),.0001)) return false;
    const auto* Section=Mesh->GetProcMeshSection(0);
    const auto Expected=Impression(S.Key,S.FeedingSite);
    if (!Expected || !Section || Section->bEnableCollision || Section->ProcVertexBuffer.Num()!=406 ||
        Section->ProcIndexBuffer.Num()!=608*3 || !PC.GetPawn()) return false;

    int32 Width=0,Height=0;
    PC.GetViewportSize(Width,Height);
    if (Width<=0 || Height<=0) return false;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(PC.GetPawn());
    int32 Pads=0,Stems=0;
    FBox2D Bounds(ForceInit);
    const auto Visible=[&](const FVector& Mark)
    {
        const FVector P=Mesh->GetComponentTransform().TransformPosition(Mark);
        FVector2D Pixel;
        if (P.ContainsNaN() || !PC.ProjectWorldLocationToScreen(P,Pixel) ||
            !(Pixel.X>=0. && Pixel.X<Width && Pixel.Y>=0. && Pixel.Y<Height) ||
            Owner.GetWorld()->LineTraceTestByChannel(Eye,P,ECC_Visibility,Params)) return false;
        Bounds+=Pixel;
        return true;
    };
    const auto& V=Section->ProcVertexBuffer;
    for (int32 I=0;I<4;++I)
    {
        const FVector P=V[I*91].Position;
        const auto& Paw=Expected->Paws[I];
        if (FMath::Abs(P.X-Paw.X+.12*Paw.Length)>.001 || FMath::Abs(P.Y-Paw.Y)>.001) return false;
        Pads+=int32(Visible(P));
    }
    for (int32 I=0;I<7;++I)
    {
        const int32 K=364+I*6;
        const FVector Base=(V[K].Position+V[K+1].Position)*.5;
        const auto& Stem=Expected->Stems[I];
        if (FMath::Abs(Base.X-Stem.X)>.001 || FMath::Abs(Base.Y-Stem.Y)>.001) return false;
        Stems+=int32(Visible((V[K+2].Position+V[K+3].Position)*.5));
    }
    const auto Span=Bounds.bIsValid ? Bounds.GetSize() : FVector2D::ZeroVector;
    UE_LOG(LogTemp,Display,TEXT("WILDS_MARK key=%u animal=%u site=%llu generation=%llu pattern=%u mesh=%u pads=%d stems=%d width=%d height=%d span_px=%.3f,%.3f"),
        S.Key,Expected->Animal,S.FeedingSite,S.ShelterGeneration,Expected->Pattern,
        uint32(Mesh->GetUniqueID()),Pads,Stems,Width,Height,Span.X,Span.Y);
    return Pads>=3 && Stems>=3 && Span.X>1. && Span.Y>1.;
}
}
