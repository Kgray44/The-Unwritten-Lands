#pragma once
#include "CoreMinimal.h"
#include "ForestArt.h"
#include "ForestArtNative.h"
#include "StudioRiverDryPopulation.h"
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
 struct FSource {unsigned Id=0;TStrongObjectPtr<UStaticMesh> Mesh;};
 struct FResident{TArray<TWeakObjectPtr<UStaticMeshComponent>> Components;};
 std::vector<QualifiedForm> Forms;
 TArray<FSource> Sources;
 TStrongObjectPtr<UStaticMesh> Small008;
 bool Small008Attempted=false,Small008Passed=false;
 TMap<FIntPoint,std::vector<ForestArt::Placement>> Near,CanopyPlans;
 TMap<FIntPoint,DryPlan> Frozen;
 TMap<FIntPoint,FResident> Residents;
 double Next=0.,NextHaloLog=0.;
 void Retire(AActor& Owner,FIntPoint Key);
};
}
