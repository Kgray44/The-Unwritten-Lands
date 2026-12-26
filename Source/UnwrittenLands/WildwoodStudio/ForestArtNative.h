#pragma once
#include "CoreMinimal.h"
#include "InstanceDataTypes.h"
#include "ForestArt.h"
#include "StudioWindBudget.h"
#include "UObject/StrongObjectPtr.h"
class AActor;
class USceneComponent;
class UPrimitiveComponent;
class UWorld;
class UTransformProviderData;
class USkeletalMesh;
class UStaticMesh;
class UInstancedSkinnedMeshComponent;
namespace WildwoodStudio::ForestArt
{
// Optional native diagnostic handles. These are weak local instance references,
// never save identifiers, gameplay objects, or a claim of GPU optical motion.
struct FSeatedItem
{
    uint64 Id=0,AssemblyId=0;Role Kind=Role::Fern;unsigned Variant=0;bool BroadFieldRoot=false,HabitatRecoveryRoot=false,HorizonRoot=false;
    TWeakObjectPtr<USceneComponent> Component;
    TWeakObjectPtr<UPrimitiveComponent> PhysicalCollider;
    FPrimitiveInstanceId SkinId;
    int32 StaticIndex=INDEX_NONE;
    FVector SourceHeel=FVector::ZeroVector,InitialHeelWorld=FVector::ZeroVector;
    double EmbedCm=0.;
};
struct FSeatProof
{
    uint64 Id=0,AssemblyId=0;Role Kind=Role::Fern;unsigned Variant=0;
    FString Source;
    FVector ActualHeelWorld=FVector::ZeroVector,TerrainWorld=FVector::ZeroVector;
    FBox ActualStaticBounds=FBox(ForceInit);
    double DistanceCm=0.,BurialCm=0.,SeatErrorCm=0.;
    bool NativeInstance=false,SurfaceReadback=false,Seated=false,MeshQueryCollision=false,ProxyQueryCollision=false,RootedContact=false,WPOEnabled=false;
};
// Tile is owned by the isolated Studio actor. No original Wildwood state,
// components, seed, or streaming registry participates in these operations.
struct FNativeTile
{
    TArray<TWeakObjectPtr<USceneComponent>> Components;
    TArray<FSeatedItem> SeatedItems; // populated only under explicit private StudioSeatWitness
    // Supplemental travel batches are owned by this same existing native tile.
    TUniquePtr<FNativeTile> TravelGrassSupplement;uint64 TravelGrassGeneration=0,TravelGrassPlanDigest=0,TravelBaseGeneration=0;
    TSet<uint64> TravelExpectedNearIds;
    unsigned HorizonRoots=0,HorizonTriangles=0;bool HorizonCanonicalCaptured=false;std::vector<Placement> HorizonCanonicalNear;
    unsigned Instances=0,TreeColliders=0,PhysicalScanInstances=0,FallbackScanColliders=0,RootedGroundInstances=0;
    uint32 PoseDigest=0;uint64 IdDigest=0;double MaxSeatDeltaCm=0.;
    bool CloverCanonicalPlanCaptured=false;std::vector<Placement> CloverCanonicalPlan; // only explicit clover research; exact original split plan, no re-planning
    bool CloverPocketProcessed=false;unsigned CloverPocketCount=0;uint64 CloverPocketIds=0;TWeakObjectPtr<USceneComponent> CloverPocketComponent; // separate static research, never canonical stock
};
struct FStudioWindModeLease;
bool BuildTile(AActor& Owner,USceneComponent& Root,const TilePlan& Plan,FNativeTile& Out,FString& Error,FStudioWindModeLease& Wind,UPrimitiveComponent* TerrainSurface=nullptr,bool SupplementalTravel=false);
void RetireTile(AActor& Owner,FNativeTile& Tile);
bool ReadNearestSeat(const FNativeTile& Tile,UPrimitiveComponent& Surface,const FVector& WorldProbe,Role Filter,FSeatProof& Out,double MaxDistanceCm=400.);
void SetStudioWind(UWorld& World,const FVector2D& WindMps);
const TCHAR* SourcePackage(Role Kind,unsigned Variant);
bool MeasureNativeCrowns(CrownMetrics& Out,FString& Error,FStudioWindModeLease& Wind);
#if UE_BUILD_DEVELOPMENT
bool VerifyPrivateCookedPalette(FString& Error);
#endif
// Only actual registered Studio tree batches; no asset loading or prefetch.
void LogNativeResidency(AActor& Owner,const FString& Stage);
// Async native resource witness for the actual player
// loading curtain. The thresholds are a conservative readiness policy, not a
// claim that every cluster/page or all distant scenery is resident.
struct FStudioVisualReadiness
{
    TAtomic<bool> Pending{false};
    TAtomic<int32> Completed{0},Sources{0},ReadySources{0},InvalidCandidates{0},ConsecutiveReady{0};
    // Render-thread-only within this curtain lease; never global prefetch state.
    TSet<uint32> AttendedPrefetched;
    TArray<uint32> LastReadyResourceIds;
    int32 RenderReadyStreak=0;
};
void RequestStudioVisualReadiness(AActor& Owner,const FVector& Eye,const FVector& Forward,
                                  TSharedRef<FStudioVisualReadiness,ESPMode::ThreadSafe> State);
// Existing qualified Lantern spruce/aspen solver uses Mode=0; lease only for
// the independent standalone Studio destination, acquired before tree build.
struct FStudioWindModeLease
{
    FStudioWindModeLease()=default;
    ~FStudioWindModeLease();
    FStudioWindModeLease(const FStudioWindModeLease&)=delete;
    FStudioWindModeLease& operator=(const FStudioWindModeLease&)=delete;
    bool Begin(UWorld& World);
    bool AdmitAsset(USkeletalMesh& Mesh,FString& Error);
    // Exact diagnostic-selected static scans already admitted in the world palette.
    // Retain only the measured proof sources until this same world is retired.
    bool RetainValidatedStaticScan(UStaticMesh& Mesh,Role Kind,unsigned VariantIndex,FString& Error);
    UStaticMesh* FindValidatedStaticScan(UWorld& World,Role Kind,unsigned VariantIndex) const;
    UTransformProviderData* ProviderFor(UWorld& World,const USkeletalMesh& Mesh) const;
    bool ApplyLeafTint(UWorld& World,const USkeletalMesh& Mesh,UInstancedSkinnedMeshComponent& Batch,FString& Error);
    void End();
private:
    TOptional<int32> Prior;
    TWeakObjectPtr<UWorld> OwnerWorld;
    // Strong references persist until all terrain tiles retire. Pointer
    // identity matters: UE batching key includes Provider->GetUniqueID().
    TStrongObjectPtr<UObject> SharedProvider;
    TMap<uint32,TStrongObjectPtr<UObject>> Assets;
    // Shared per-species diagnostic MIDs; lifetime matches the world assembly
    // owner and all registered tiles, never per-tree/per-tile creation.
    TMap<int32,TStrongObjectPtr<UObject>> LeafTintMaterials;
    TMap<uint32,TStrongObjectPtr<UObject>> ValidatedStaticScans;
    WildwoodStudio::WindBudget::Cost Budget;
};
}
