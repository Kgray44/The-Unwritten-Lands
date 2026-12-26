#include "StudioTravelGrassNative.h"
#include "StudioHanamiPreview02Native.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include <cstring>
namespace WildwoodStudio::ForestArt {
namespace T=HanamiTravelGrassStock;namespace B=HanamiBroadField;namespace H=HanamiHorizonEcology;
namespace {
    bool ExactScope(){return HanamiPreview02Scope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TravelGrassStock"))&&FParse::Param(FCommandLine::Get(),TEXT("StudioSeatWitness"))&&FParse::Param(FCommandLine::Get(),TEXT("unattended"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));}
}
uint64 FTravelGrassNative::Digest(const TilePlan& Supplement){
    // Exact ordered source identities and IEEE physical position/orientation.
    // This is a source plan fingerprint, not a rendered pose claim.
    uint64 Value=Mix(uint64(uint32(Supplement.X))<<32|uint64(uint32(Supplement.Y)));
    const auto Add=[&](double Number){uint64 Bits=0;static_assert(sizeof(Bits)==sizeof(Number));std::memcpy(&Bits,&Number,sizeof(Bits));Value=Mix(Value^Bits);};
    for(const auto& Entry:Supplement.Items){
        Value=Mix(Value^Entry.Id);Value=Mix(Value^Entry.AssemblyId);Value=Mix(Value^Entry.ParentId);Value=Mix(Value^uint64(Entry.Variant));
        Add(Entry.X);Add(Entry.Y);Add(Entry.Z);Add(Entry.NX);Add(Entry.NY);Add(Entry.NZ);Add(Entry.Yaw);Add(Entry.Scale);Add(Entry.EmbedM);Add(Entry.TargetLengthM);Add(Entry.HeelRadiusM);Add(Entry.GrassSwardLight);
        Value=Mix(Value^uint64(Entry.Group)^uint64(Entry.Kind)<<8^uint64(Entry.Interaction)<<16^uint64(Entry.HorizonRoot)<<24);
    }
    return Value;
}
bool FTravelGrassNative::Commit(AActor& Owner,USceneComponent& Root,UPrimitiveComponent& Terrain,FStudioWindModeLease& Wind,
    FNativeTile& Base,const Ready& Lease,const TilePlan& Supplement,uint64 ActualCanonicalGeneration,uint64 ActualPlanDigest,
    const TSet<uint64>& ActualNearIds,bool ExplicitTravelScope,FString& Error){
    const auto Fail=[&](const TCHAR* Why){Error=Why;return false;};
    if(!IsInGameThread()||!ExplicitTravelScope||!ExactScope()||!T::Good(Lease)||Base.TravelGrassSupplement||
       Lease.CanonicalGeneration!=ActualCanonicalGeneration||Lease.PlanDigest!=ActualPlanDigest||Lease.PlanDigest!=Digest(Supplement)||
       Supplement.X!=Lease.Tile.X||Supplement.Y!=Lease.Tile.Y||Supplement.Truncated||Supplement.Items.size()!=Lease.Stock.Roots||
       !Root.IsRegistered()||!Terrain.IsRegistered()||Root.GetOwner()!=&Owner||Terrain.GetOwner()!=&Owner)return Fail(TEXT("Travel grass exact supplement generation/owner"));
    if(Base.SeatedItems.Num()!=int32(Base.Instances))return Fail(TEXT("Travel grass actual canonical seat roster incomplete"));
    TSet<uint64> NewIds,ActualBaseIds;
    for(const auto& Existing:Base.SeatedItems){if(!Existing.Id||!Existing.Component.IsValid()||!Existing.Component->IsRegistered()||ActualBaseIds.Contains(Existing.Id))return Fail(TEXT("Travel grass actual canonical component/identity"));ActualBaseIds.Add(Existing.Id);}
    const bool Broad=Lease.Tile.Layer==T::Role::Broad;
    if(Broad&&ActualNearIds.Num()!=ActualBaseIds.Num())return Fail(TEXT("Travel grass actual near parent roster incomplete"));
    if(Broad)for(uint64 Id:ActualBaseIds)if(!ActualNearIds.Contains(Id))return Fail(TEXT("Travel grass exact current canonical near roster"));
    unsigned NearCost=0,TallCost=0;
    for(const auto& P:Supplement.Items){
        if(!P.Id||NewIds.Contains(P.Id)||ActualNearIds.Contains(P.Id)||ActualBaseIds.Contains(P.Id)||P.Kind!=Role::Grass||
           P.Interaction!=Contact::Rooted||P.Scale!=1.||P.HabitatRecoveryTriangles||P.The8CResearch)return Fail(TEXT("Travel grass duplicate/ineligible supplemental source"));
        if(Broad){
            const auto* S=B::Find(P.Variant);if(!S||P.Group!=Assembly::GrassField||P.HorizonRoot||!ActualNearIds.Contains(P.ParentId))return Fail(TEXT("Travel grass actual retained broad parent"));
            (S->Tall?TallCost:NearCost)+=S->Triangles;
        }else{
            const auto* S=H::Find(P.Variant);if(!S||!P.HorizonRoot||P.Group!=Assembly::GroundMass)return Fail(TEXT("Travel grass exact old native horizon source"));
            TallCost+=S->Upper;
        }
        NewIds.Add(P.Id);
    }
    if(NearCost!=Lease.Stock.NearTriangles||TallCost!=Lease.Stock.TallTriangles||
       (Broad?(Supplement.HanamiFieldRoots!=Lease.Stock.Roots||Supplement.HanamiFieldPatches!=Lease.Stock.Patches||Supplement.HorizonRoots!=0):
              (Supplement.HorizonRoots!=Lease.Stock.Roots||Supplement.HorizonTriangles!=TallCost||Supplement.HanamiFieldRoots!=0)))
        return Fail(TEXT("Travel grass exact source stock"));
    // Existing renderer and contact owner, original source variants and
    // exact original field/horizon culls; no new mesh, material, WPO or actor.
    const double Started=FPlatformTime::Seconds();
    auto NewTile=MakeUnique<FNativeTile>();if(!BuildTile(Owner,Root,Supplement,*NewTile,Error,Wind,&Terrain,true)){RetireTile(Owner,*NewTile);return false;}
    const auto Drop=[&](const TCHAR* Why){RetireTile(Owner,*NewTile);return Fail(Why);};
    if(NewTile->Instances!=Lease.Stock.Roots||NewTile->SeatedItems.Num()!=int32(Lease.Stock.Roots)||NewTile->TreeColliders||NewTile->FallbackScanColliders)return Drop(TEXT("Travel grass actual registered count/collision"));
    TSet<uint64> Registered;double MaximumCm=0.;
    for(const auto& Item:NewTile->SeatedItems){
        auto* Group=Cast<UHierarchicalInstancedStaticMeshComponent>(Item.Component.Get());FTransform Pose;
        if(!Group||!Group->IsRegistered()||!NewIds.Contains(Item.Id)||Registered.Contains(Item.Id)||Item.PhysicalCollider.IsValid()||
           Group->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||Group->CanEverAffectNavigation()||!Group->GetInstanceTransform(Item.StaticIndex,Pose,true)||
           !Pose.GetScale3D().Equals(FVector(1.),.0001)||Item.BroadFieldRoot!=Broad||Item.HorizonRoot==Broad)return Drop(TEXT("Travel grass actual native component and stable ID"));
        const FVector Heel=Pose.TransformPosition(Item.SourceHeel);FHitResult Hit;
        const double Residual=Terrain.LineTraceComponent(Hit,Heel+FVector(0,0,20.),Heel-FVector(0,0,20.),FCollisionQueryParams::DefaultQueryParam)&&Hit.GetComponent()==&Terrain?
             FMath::Abs(Hit.ImpactPoint.Z-Heel.Z-Item.EmbedCm):100.;
        if(Residual>1.5)return Drop(TEXT("Travel grass actual root seat"));
        MaximumCm=FMath::Max(MaximumCm,Residual);Registered.Add(Item.Id);
    }
    if(Registered.Num()!=NewIds.Num())return Drop(TEXT("Travel grass actual registered identity mismatch"));
    // Only the supplemental child changes. Base canonical count/digests and
    // gameplay interaction ownership stay byte-identical.
    Base.TravelGrassGeneration=Lease.CanonicalGeneration;Base.TravelGrassPlanDigest=Lease.PlanDigest;
    Base.TravelGrassSupplement=MoveTemp(NewTile);
    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRAVEL_GRASS_COMMIT tile=%d,%d broad=%d generation=%llu plan=%016llx actual_roots=%u near_source_tri=%u tall_source_tri=%u actual_root_max_cm=%.8f build_ms=%.3f canonical_unchanged=1 no_near_duplicate=1 optical=0 release=0"),
        Lease.Tile.X,Lease.Tile.Y,int32(Broad),Lease.CanonicalGeneration,Lease.PlanDigest,Lease.Stock.Roots,NearCost,TallCost,MaximumCm,1000.*(FPlatformTime::Seconds()-Started));
    return true;
}
bool FTravelGrassNative::Retire(AActor& Owner,FNativeTile& Base,const Ready& Lease,bool ExplicitTravelScope){
    if(!IsInGameThread()||!ExplicitTravelScope||!ExactScope()||!Base.TravelGrassSupplement||
       Lease.CanonicalGeneration!=Base.TravelGrassGeneration||Lease.PlanDigest!=Base.TravelGrassPlanDigest)return false;
    auto& Child=*Base.TravelGrassSupplement;TArray<TWeakObjectPtr<USceneComponent>> Previous=Child.Components;
    RetireTile(Owner,Child);
    for(const auto& Weak:Previous)if(auto* Component=Weak.Get();Component&&Component->IsRegistered())return false;
    Base.TravelGrassSupplement.Reset();Base.TravelGrassGeneration=0;Base.TravelGrassPlanDigest=0;Base.TravelExpectedNearIds.Reset();
    return true;
}
}
