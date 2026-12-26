#pragma once
// Explicit one-specimen diagnostic only; not a production population owner.
#include "StudioBedrockTriangleSeat.h"
#include "StudioAdaptiveMesh.h"
#include "CoreMinimal.h"
class AActor;class UPrimitiveComponent;class UStaticMesh;
namespace WildwoodStudio::RiverSuccession {
struct FSmall008ActualWitness {
 BedrockTriangleSeat::Fit Fit;
 unsigned NativeRimEndpoints=0,SourceSurface=0,SimpleSurface=0,ComplexSurface=0,NearSimple=0,NearComplex=0,SimpleEmpty=0,ComplexEmpty=0,WorldSurface=0,PawnSweeps=0;
 double MaxTerrainDeltaM=0.,MaxSimpleDeltaM=0.,MaxComplexDeltaM=0.,MaxWorldDeltaM=0.,QueryP95Ms=0.,WitnessMs=0.;
 bool SourceExact=false,ActualTerrain=false,AuthoredSimpleAgrees=false,ActualWorldQuery=false,PhysicalQueryPass=false;
};
// Caller must bind the exact owner-only licensed package receipt before loading,
// choose an actual current terrain site with complete live art/spawn/traversal
// clearance, and preserve explicit separate scope. No persistent components.
// The fixture does not approve gameplay, optics, navigation, release, or physics
// simulation. A negative original convex hull is a genuine HOLD.
bool SelectSmall008CurrentTile(AActor& Owner,UStaticMesh& Asset,const AdaptiveMesh& Terrain,int32 TileX,int32 TileY,TFunctionRef<bool(const BedrockTriangleSeat::Pose&,const FTransform&,const FBox&,const BedrockTriangleSeat::Fit&)> Clear,BedrockTriangleSeat::Pose& OutPose);
bool WitnessSmall008Native(AActor& Owner,UPrimitiveComponent& Surface,UStaticMesh& Asset,const AdaptiveMesh& Terrain,const BedrockTriangleSeat::Pose& Pose,FSmall008ActualWitness& Out);
}
