#pragma once
#include "ForestArtNative.h"
#include "HanamiTravelGrassStock.h"
namespace WildwoodStudio::ForestArt {
// The supplement belongs to the existing canonical near/canopy tile, never
// to a second world actor. This adapter has no current activation callsite.
struct FTravelGrassNative {
    using Ready=HanamiTravelGrassStock::ReadyPlan;
    static uint64 Digest(const TilePlan& Supplement);
    static bool Commit(AActor& Owner,USceneComponent& Root,UPrimitiveComponent& Terrain,FStudioWindModeLease& Wind,
        FNativeTile& Base,const Ready& Lease,const TilePlan& Supplement,
        uint64 ActualCanonicalGeneration,uint64 ActualPlanDigest,const TSet<uint64>& ActualNearIds,
        bool ExplicitTravelScope,FString& Error);
    static bool Retire(AActor& Owner,FNativeTile& Base,const Ready& Lease,bool ExplicitTravelScope);
};
}
