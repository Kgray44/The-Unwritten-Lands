#pragma once
#include "CoreMinimal.h"
#include "Shrub03Accent.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
class AActor;class UPrimitiveComponent;class UHierarchicalInstancedStaticMeshComponent;
namespace WildwoodStudio::ShrubPopulation
{
bool Requested();
bool Scope(AActor& Owner,FString& Dir);
struct FAccentSeat {Ecology::Shrub03::Accent Accent;FVector Root;};
struct FTile
{
    TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> Batch;
    int32 Count=0;uint64 IdDigest=0;bool Edge=false;
};
struct FOwner
{
    bool Active=false;
    Ecology::Shrub03::Admission Admission;
    std::array<Ecology::Shrub03::SourceBounds,4> Native{};
    TStrongObjectPtr<UStaticMesh> Mesh;
    TStrongObjectPtr<UMaterialInterface> Material;
    TMap<FIntPoint,FTile> Tiles;
    // Persist accepted visual IDs within this isolated world lifetime so
    // re-entry cannot silently change a previously admitted tile.
    TMap<FIntPoint,TArray<FAccentSeat>> FrozenSeats;
    bool Begin(AActor& Owner,bool CanonicalPalette);
    bool Build(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const TArray<FAccentSeat>& Seats,unsigned OrdinaryCount,bool Edge);
    void Retire(AActor& Owner,FIntPoint Key);
    void End(AActor& Owner);
};
}
