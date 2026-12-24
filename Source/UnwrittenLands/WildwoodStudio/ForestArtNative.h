#pragma once
#include "CoreMinimal.h"
#include "ForestArt.h"
class AActor;
class USceneComponent;
class UPrimitiveComponent;
class UWorld;
namespace WildwoodStudio::ForestArt
{
// Tile is owned by the isolated Studio actor. No original Wildwood state,
// components, seed, or streaming registry participates in these operations.
struct FNativeTile
{
    TArray<TWeakObjectPtr<USceneComponent>> Components;
    unsigned Instances=0,TreeColliders=0,PhysicalScanInstances=0,FallbackScanColliders=0,RootedGroundInstances=0;
    uint32 PoseDigest=0;uint64 IdDigest=0;double MaxSeatDeltaCm=0.;
};
bool BuildTile(AActor& Owner,USceneComponent& Root,const TilePlan& Plan,FNativeTile& Out,FString& Error,UPrimitiveComponent* TerrainSurface=nullptr);
void RetireTile(AActor& Owner,FNativeTile& Tile);
void SetStudioWind(UWorld& World,const FVector2D& WindMps);
const TCHAR* SourcePackage(Role Kind,unsigned Variant);
bool MeasureNativeCrowns(CrownMetrics& Out,FString& Error);
// Only actual registered Studio tree batches; no asset loading or prefetch.
void LogNativeResidency(AActor& Owner,const FString& Stage);
// Existing qualified Lantern spruce/aspen solver uses Mode=0; lease only for
// the independent standalone Studio destination, acquired before tree build.
struct FStudioWindModeLease
{
    FStudioWindModeLease()=default;
    ~FStudioWindModeLease();
    FStudioWindModeLease(const FStudioWindModeLease&)=delete;
    FStudioWindModeLease& operator=(const FStudioWindModeLease&)=delete;
    bool Begin(UWorld& World);
    void End();
private:
    TOptional<int32> Prior;
};
}
