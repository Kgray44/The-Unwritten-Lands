#pragma once
#include "../../Horizon.h"
#include "YokeStem.h"
#include "../Arbor/Folia.h"
#include "../Arbor/Leader.h"
#include "../Arbor/Scaffold.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"

// Game thread only. Landscape can observe a registered survivor directly.
// Tether must verify first impact, pawn sweep and side normal independently.
// This observation does not authorize a catch.
namespace Verdant::Biosphere::Woodland::Yoke
{
using Instances=UHierarchicalInstancedStaticMeshComponent;

// Core must bind the complete slot and material to a distinct current
// display lifetime before passing a nonzero edition. No loading or swapping.
struct Edition
{
    unsigned Revision{};
    Id Generation{};
    bool operator==(const Edition&) const=default;
    bool Valid() const
    {
        return (!Revision && !Generation) || (Revision==7101 && Generation);
    }
};

struct Key
{
    FGuid World{};
    int32 Revision{},BankEdition{};
    uint32 IslandDigest{},Producer{},Terrain{};
    Id Population{},StemId{};
    unsigned Form{};
    Edition Art{};
    bool operator==(const Key&) const=default;
};

struct Observation
{
    Key Address;
    Witness Site;
    BankStand::Mounted Mount; // component pose and physical body, island SI
    TWeakObjectPtr<Instances> Trunks,Visible;
    TWeakObjectPtr<UStaticMesh> Model,Carrier;
    TWeakObjectPtr<UBodySetup> Setup;
    TWeakPtr<const BeltMix> Stand;
    // Identity comparisons only. Do not dereference borrowed historical
    // addresses. A weak parent stand and component serials guard lifetime.
    const World* Field=nullptr;
    const Canopy* Parents=nullptr;
    const FBodyInstance* Registered=nullptr;
    FTransform Origin=FTransform::Identity,CarrierPose=FTransform::Identity;
    Terra::Valley::Site GroundSample{};
};

// Use the registered Arbor asset, never an assumed mesh inferred from
// the capsule. Refuse unqualified display fallbacks and ambiguous groups.
inline bool Display(const Witness& w,const UStaticMesh& asset,Edition art={})
{
    const auto matches=[&](const FString& name)
    {
        return asset.GetPathName()==FString::Printf(
            TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*name,*name);
    };
    if (!art.Valid()) return false;
    if (art.Revision && !w.Slope && w.Tree.Form==302 && w.Slot==0)
        return matches(TEXT("SM_Bearing_Lantern"));
    if (w.Slope)
    {
        const auto* a=Arbor::Hillside::BankFor(w.Tree.Form);
        return (a && matches(UTF8_TO_TCHAR(a->Mesh))) ||
               (w.Tree.Form==203 && matches(UTF8_TO_TCHAR(Arbor::Hillside::ScaffoldReach.Mesh)));
    }
    if (const auto* a=TreeArt::FoliaFor(w.Tree.Form,w.Slot))
        return matches(FString::Printf(TEXT("SM_Folia_%s"),UTF8_TO_TCHAR(a->Name)));
    const auto* leader=TreeArt::LeaderFor(w.Tree.Form);
    return leader && matches(UTF8_TO_TCHAR(leader->Mesh));
}

inline bool RootCurrent(AIsland& land,const Witness& site)
{
    const auto& p=site.Tree;
    const auto& g=site.Ground;
    const auto origin=land.GetActorTransform();
    const FVector pivot=FVector(p.X,p.Y,p.Z)*100.;
    // Actual 4 m collision surface only. Never substitute the source height
    // for a cut bank. Check the pivot discrepancy BEFORE sampling the cone.
    double z=0.;
    if (!land.FloorAt(origin.TransformPosition(pivot),z) || !PlantContact::Finite(z) ||
        FMath::Abs(z-pivot.Z)>.025) return false;
    const FTransform surface(FQuat::Identity,FVector(pivot.X,pivot.Y,z));
    return land.SupportsRootCone(surface,100.*g.HoldM,g.Limit);
}

inline bool DryPatch(AIsland& land,const Witness& site)
{
    if (!RootCurrent(land,site)) return false;
    const auto& p=site.Tree;
    const auto& g=site.Ground;
    const auto origin=land.GetActorTransform();
    const FVector pivot=FVector(p.X,p.Y,p.Z)*100.;
    // The bank additions were drawn from the closed 15 m fitted halo.
    // This reader lacks their carved-ground witness. Exclude that whole
    // corridor, even when the raw course field reports a distant channel.
    const auto course=land.TraceCreekCourse();
    if (course.Num()<2 || course.Num()>int32(Coast::BendCapacity)) return false;
    const auto xy=[&](const FVector& v)
    {
        const auto q=origin.InverseTransformPosition(v);
        return FVector2D(q.X-pivot.X,q.Y-pivot.Y);
    };
    auto a=xy(course[0]);
    const double reach=100.*(15.+g.HoldM+PlantContact::PairM);
    for (int32 i=1;i<course.Num();++i)
    {
        const auto b=xy(course[i]),d=b-a;
        const double length=d.SizeSquared();
        if (!(length>0.) || !PlantContact::Finite(length)) return false;
        const auto nearPoint=a+d*FMath::Clamp(-(a|d)/length,0.,1.);
        if (!(nearPoint.SizeSquared()>reach*reach)) return false;
        a=b;
    }
    return true;
}

inline std::optional<Observation> Inspect(AIsland& land,Id stem,Id population,int32 item,Edition art={})
{
    if (!art.Valid() || !IsInGameThread() || !IsValid(&land) || !land.HasAuthority() || land.GetNetMode()!=NM_Standalone ||
        !land.Ready || !land.IsWildwood() || land.IsShowcase() || !land.WorldId.IsValid() ||
        !land.Digest || land.AuthoredRevision!=1 || land.Recipe.ForestVersion!=2 ||
        (land.Recipe.BankEdition!=0 && land.Recipe.BankEdition!=1) || item<0 ||
        !land.GetActorScale3D().Equals(FVector::OneVector,.00001) ||
        !land.GetActorUpVector().Equals(FVector::UpVector,.00001)) return {};
    const auto* surface=land.ReadyValley();
    const auto* trees=land.ReadyCanopy();
    auto* trunks=land.WildwoodCarrier();
    const auto stand=land.MidstoryStand;
    if (!surface || !trees || !stand || !IsValid(trunks) || trunks->GetOwner()!=&land ||
        !trunks->IsRegistered() || !trunks->IsQueryCollisionEnabled() ||
        trunks->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        trunks->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
        trunks->GetInstanceCount()!=land.WildwoodBodies() || item>=trunks->GetInstanceCount()) return {};
    Terra::Valley::Site sample{};
    const auto w=Resolve(*surface,*trees,*stand,unsigned(land.WildwoodBodies()),stem,population,item,&sample);
    if (!w || !DryPatch(land,*w)) return {};
    const auto& p=w->Tree;
    const Key key{land.WorldId,land.AuthoredRevision,land.Recipe.BankEdition,land.Digest,
                  surface->Producer,surface->Digest,population,p.Id,p.Form,art};
    UStaticMesh* carrier=trunks->GetStaticMesh();
    if (!IsValid(carrier) || carrier!=land.Spruce.Get() || carrier->GetFName()!=TEXT("SM_FirNanite"))
        return {};
    auto* setup=carrier->GetBodySetup();
    const auto* body=trunks->GetBodyInstance(NAME_None,false,item);
    FTransform hidden;
    if (!setup || setup->AggGeom.GetElementCount()!=1 || setup->AggGeom.SphylElems.Num()!=1 ||
        !body || !body->IsValidBodyInstance() || body->IsInstanceSimulatingPhysics() ||
        !body->Scale3D.Equals(FVector(p.Scale),.00001) ||
        !trunks->GetInstanceTransform(item,hidden,true) || !hidden.IsValid()) return {};
    const auto origin=land.GetActorTransform();
    const auto vec=[](const FVector& v){return PlantContact::Vector{v.X,v.Y,v.Z};};
    const auto pose=[&](const FTransform& global)
    {
        const auto a=global.GetRelativeTransform(origin);
        return PlantContact::Readback{p.Id,p.Form,vec(a.GetLocation()*.01),vec(a.GetScaledAxis(EAxis::X)),
                                     vec(a.GetScaledAxis(EAxis::Y)),vec(a.GetScaledAxis(EAxis::Z))};
    };
    const auto physical=body->GetUnrealWorldTransform();
    if (!physical.IsValid() || !physical.GetLocation().Equals(hidden.GetLocation(),.1) ||
        !physical.GetRotation().Equals(hidden.GetRotation(),.00001)) return {};
    auto actual=physical.GetRelativeTransform(origin);
    actual.SetScale3D(body->Scale3D);
    const auto& shape=setup->AggGeom.SphylElems[0];
    const auto axis=actual.TransformVectorNoScale(shape.Rotation.RotateVector(FVector::UpVector));
    BankStand::Mounted m{pose(hidden),vec(actual.TransformPosition(shape.Center)*.01),vec(axis),
                         .01*shape.Radius*body->Scale3D.X,.01*(shape.Length+2.*shape.Radius)*body->Scale3D.Z};
    if (!BankStand::Aligned(p,m) || m.Radius<.14 || m.Radius>.175) return {};
    TArray<Instances*> groups;
    land.GetComponents(groups);
    Instances* found=nullptr;
    for (auto* group:groups)
    {
        if (!IsValid(group) || group==trunks || group->GetOwner()!=&land ||
            !group->IsRegistered() || !group->IsVisible() || group->bHiddenInGame ||
            group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
            group->GetInstanceCount()!=int32(w->VisualCount) ||
            !IsValid(group->GetStaticMesh()) || !Display(*w,*group->GetStaticMesh(),art)) continue;
        FTransform shown;
        if (found || !group->GetInstanceTransform(int32(w->Visual),shown,true) || !shown.IsValid()) return {};
        m.Display=pose(shown);
        if (!BankStand::Aligned(p,m)) return {};
        found=group;
    }
    if (!found || land.Recipe.ForestVersion!=2 || land.WorldId!=key.World || land.Digest!=key.IslandDigest ||
        land.AuthoredRevision!=key.Revision || land.Recipe.BankEdition!=key.BankEdition ||
        land.MidstoryStand!=stand || land.ReadyValley()!=surface || land.ReadyCanopy()!=trees ||
        trees->Snapshot()!=population || land.WildwoodCarrier()!=trunks) return {};
    return Observation{key,*w,m,trunks,found,found->GetStaticMesh(),carrier,setup,
        TWeakPtr<const BeltMix>(stand),surface,trees,body,origin,hidden,sample};
}

// Bounded, game-thread recheck for closure/pull. No course search, whole
// stand scan, grouping, HISM render index, asset load or new shot. The
// original dry exclusion holds only within exactly the same immutable
// island, terrain, recipe, sealed parents and registered component lifetime.
// The host must also invalidate a changed external art or contact ticket.
inline bool Current(AIsland& land,const Observation& old)
{
    if (!IsInGameThread() || !IsValid(&land) || !land.HasAuthority() ||
        land.GetNetMode()!=NM_Standalone || !land.Ready || !land.IsWildwood() ||
        land.IsShowcase() || !old.Address.Art.Valid()) return false;
    const auto& key=old.Address;
    const auto& w=old.Site;
    const auto& p=w.Tree;
    const auto stand=old.Stand.Pin();
    const auto* surface=land.ReadyValley();
    const auto* canopy=land.ReadyCanopy();
    if (!stand || land.MidstoryStand!=stand || !surface || surface!=old.Field ||
        !canopy || canopy!=old.Parents || !key.Population || canopy->Snapshot()!=key.Population ||
        key.World!=land.WorldId || key.IslandDigest!=land.Digest || key.Revision!=land.AuthoredRevision ||
        key.Producer!=surface->Producer || key.Terrain!=surface->Digest ||
        land.Recipe.ForestVersion!=2 || land.Recipe.BankEdition!=key.BankEdition ||
        !old.Origin.Equals(land.GetActorTransform(),1.e-7) ||
        key.StemId!=p.Id || key.Form!=p.Form || !Mature(p.Form)) return false;
    const auto rows=stand->Rows();
    const auto frozen=canopy->Parent(w.Parent);
    if (!frozen || rows.size()!=canopy->Count() || w.Parent>=rows.size() ||
        !Identical(*frozen,p) || !Identical(rows[w.Parent].Tree,p) || rows[w.Parent].Slope!=w.Slope ||
        stand->Stats().Physical!=unsigned(land.WildwoodBodies())) return false;
    auto* trunks=old.Trunks.Get();
    auto* group=old.Visible.Get();
    auto* carrier=old.Carrier.Get();
    auto* asset=old.Model.Get();
    auto* setup=old.Setup.Get();
    if (!trunks || !group || !asset || !carrier || !setup ||
        trunks!=land.WildwoodCarrier() || trunks->GetOwner()!=&land || group->GetOwner()!=&land ||
        !trunks->IsRegistered() || !trunks->IsQueryCollisionEnabled() ||
        trunks->GetCollisionResponseToChannel(ECC_Pawn)!=ECR_Block ||
        trunks->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block ||
        trunks->GetInstanceCount()!=land.WildwoodBodies() || w.Body>=stand->Stats().Physical ||
        !group->IsRegistered() || !group->IsVisible() || group->bHiddenInGame ||
        group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
        group->GetInstanceCount()!=int32(w.VisualCount) || w.Visual>=w.VisualCount ||
        group->GetStaticMesh()!=asset || trunks->GetStaticMesh()!=carrier || land.Spruce.Get()!=carrier ||
        carrier->GetBodySetup()!=setup || setup->AggGeom.GetElementCount()!=1 ||
        setup->AggGeom.SphylElems.Num()!=1) return false;
    FTransform hidden,shown;
    const auto* body=trunks->GetBodyInstance(NAME_None,false,int32(w.Body));
    if (!body || body!=old.Registered || !body->IsValidBodyInstance() || body->IsInstanceSimulatingPhysics() ||
        !body->Scale3D.Equals(FVector(p.Scale),.00001) ||
        !trunks->GetInstanceTransform(int32(w.Body),hidden,true) || !hidden.IsValid() ||
        !hidden.Equals(old.CarrierPose,1.e-7) ||
        !group->GetInstanceTransform(int32(w.Visual),shown,true) || !shown.IsValid()) return false;
    const auto physical=body->GetUnrealWorldTransform();
    if (!physical.IsValid() || !physical.GetLocation().Equals(hidden.GetLocation(),.1) ||
        !physical.GetRotation().Equals(hidden.GetRotation(),.00001)) return false;
    const auto local=shown.GetRelativeTransform(old.Origin);
    auto actual=physical.GetRelativeTransform(old.Origin);
    actual.SetScale3D(body->Scale3D);
    const auto& shape=setup->AggGeom.SphylElems[0];
    const auto axis=actual.TransformVectorNoScale(shape.Rotation.RotateVector(FVector::UpVector));
    const auto vec=[](const FVector& v){return PlantContact::Vector{v.X,v.Y,v.Z};};
    const BankStand::Mounted now{
        {p.Id,p.Form,vec(local.GetLocation()*.01),vec(local.GetScaledAxis(EAxis::X)),
         vec(local.GetScaledAxis(EAxis::Y)),vec(local.GetScaledAxis(EAxis::Z))},
        vec(actual.TransformPosition(shape.Center)*.01),vec(axis),
        .01*shape.Radius*body->Scale3D.X,.01*(shape.Length+2.*shape.Radius)*body->Scale3D.Z};
    const auto& m=old.Mount;
    if (!BankStand::Aligned(p,now) || now.Display.Pivot!=m.Display.Pivot ||
        now.Display.X!=m.Display.X || now.Display.Y!=m.Display.Y || now.Display.Z!=m.Display.Z ||
        now.Center!=m.Center || now.Axis!=m.Axis || now.Radius!=m.Radius || now.Height!=m.Height) return false;
    const auto roots=Measure(p,w.Slope,old.GroundSample,[&](int i){return surface->HeightCm(i);});
    return roots && *roots==w.Ground && RootCurrent(land,w);
}

// Revalidate after the host repeats the hit. Never store a slot in a save.
inline bool Same(const Observation& a,const Observation& b)
{
    return a.Address==b.Address && a.Trunks.IsValid() && a.Trunks==b.Trunks &&
        a.Visible.IsValid() && a.Visible==b.Visible && a.Model.IsValid() && a.Model==b.Model &&
        a.Site.Body==b.Site.Body && a.Site.Parent==b.Site.Parent && a.Site.Visual==b.Site.Visual &&
        a.Site.Slope==b.Site.Slope && Identical(a.Site.Tree,b.Site.Tree);
}
}
