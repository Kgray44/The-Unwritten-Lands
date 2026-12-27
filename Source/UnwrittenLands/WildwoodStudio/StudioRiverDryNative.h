#pragma once
#include "CoreMinimal.h"
#include "ForestArt.h"
#include "ForestArtNative.h"
#include "StudioRiverDryPopulation.h"
#include "StudioRiverSedimentFragments.h"
#include "StudioBankShelfNative.h"
#include "Async/Future.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
class UPrimitiveComponent;class UStaticMeshComponent;
namespace WildwoodStudio::RiverSuccession {
struct FStudioRiverDryOwner{
 using FTileMap=TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>;
 bool Active=false,Failed=false,ShoreArt=false,ShoreBands=false;
 bool Begin(AActor& Owner,bool NativeCC0);
 void Remember(FIntPoint Key,bool Canopy,const ForestArt::TilePlan& Plan);
 void Forget(AActor& Owner,FIntPoint Key,bool Canopy);
 bool Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,double Now,uint64 Seed,const TerrainField& Field,const AdaptiveMesh& Terrain,const FTileMap& LiveNear,const FTileMap& LiveCanopy);
 void End(AActor& Owner);
private:
 struct FSource {unsigned Id=0;TStrongObjectPtr<UStaticMesh> Mesh;FTransform SourceToLocal=FTransform::Identity;};
 struct FResident{TArray<TWeakObjectPtr<UStaticMeshComponent>> Components;};
 std::vector<QualifiedForm> Forms;
 TArray<FSource> Sources;
 TStrongObjectPtr<UStaticMesh> Small008;
 bool Small008Attempted=false,Small008Passed=false;
 TMap<FIntPoint,std::vector<ForestArt::Placement>> Near,CanopyPlans;
 TMap<FIntPoint,DryPlan> Frozen;
 FStudioBankShelfNative BankShelf;
 bool SedimentActive=false,SedimentPlanning=false,SedimentDrop=false,SedimentReady=false;
 std::vector<SedimentFragments::Form> SedimentForms;
 struct FSedimentJob {SedimentFragments::Plan Plan;bool GeometryExact=false;};
 TFuture<FSedimentJob> SedimentFuture;
 bool SedimentGeometryChecked=false;
 FString SedimentExpectedGeometry,SedimentExpectedRecipe;
 uint64 SedimentExpectedSeed=0;uint32 SedimentExpectedVertices=0,SedimentExpectedIndices=0;
 uint64 SedimentLastFrame=MAX_uint64;
 SedimentFragments::Plan SedimentPlan;
 FIntPoint SedimentKey=FIntPoint::ZeroValue;
 std::size_t SedimentIndex=0;
 TMap<FIntPoint,TArray<uint64>> SedimentFrozen;
 struct FSedimentPoint {FVector Local;uint8 Kind=0;};
 TArray<FSedimentPoint> SedimentChecks;
 int32 SedimentCheckIndex=0;
 FTransform SedimentPose;
 double SedimentBurial=0.,SedimentCrest=0.,SedimentRim=0.,SedimentDelta=0.;
 unsigned SedimentVisible=0,SedimentHeld=0,SedimentRimChecks=0;
 bool BeginSediment(AActor& Owner,const FString& Dir);
 bool AdvanceSediment(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& Walker,const FVector2D& Spawn,double SpawnYaw,uint64 Seed,const AdaptiveMesh& Terrain,const FTileMap& LiveNear,const FTileMap& LiveCanopy);
 void ClearSedimentPending();
 TMap<FIntPoint,FResident> Residents;
 double Next=0.,NextHaloLog=0.;
 void Retire(AActor& Owner,FIntPoint Key);
};
}
