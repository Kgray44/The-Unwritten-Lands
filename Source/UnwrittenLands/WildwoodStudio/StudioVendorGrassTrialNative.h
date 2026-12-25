#pragma once
#include "CoreMinimal.h"
#include "VendorGrassSources.h"
#include "StudioClovirenInteractionLease.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
class AActor;class UPrimitiveComponent;class UInstancedStaticMeshComponent;
namespace WildwoodStudio
{
struct FStudioVendorInteractionPatch
{
    uint64 Id=0,Source=0;FVector2D LocalM=FVector2D::ZeroVector;FTransform Actual=FTransform::Identity;FVector WorldCenter=FVector::ZeroVector;FBox Bounds=FBox(ForceInit);FLinearColor Player;FVector2D OwnerWind=FVector2D::ZeroVector;float Direction=0.f,Amplitude=0.f;bool Grounded=false;
};
struct FStudioVendorGrassTrial
{
    bool Begin(AActor& Owner,const FString& Dir,bool DenseRequested,bool MeadowRequested=false);
    bool AdvanceWind(const FVector2D& WindOwner);
    bool AdvanceInteraction(){return !InteractionLease.Active()||InteractionLease.Advance();}
    bool InteractionPatch(const FVector2D& NearM,uint64 Wanted,FStudioVendorInteractionPatch& Out)const;
    bool AdvanceTile(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const FVector2D& WalkerM,uint64 Seed,
        const TFunction<ForestArt::Site(double,double)>& Sample,const TFunction<double(double,double,const ForestArt::Site&)>& Light,
        const TFunction<double(double,double)>& Patch,const TFunction<bool(double,double,double)>& Clear,const TFunction<bool(double,double,double)>& ClearRoot);
    void Cull(AActor& Owner,FIntPoint Focus);
    void Retire(AActor& Owner,FIntPoint Key);
    void End(AActor& Owner);
    bool Needs(FIntPoint Key,const FVector2D& WalkerM)const;
    bool Witness(const FVector2D& WalkerM,int32 Station)const;
private:
    using FSource=Ecology::AuthoredGrassFamily::Source;
    using FSeat=Ecology::AuthoredGrassFamily::Seat;
    struct FTile {TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Batches;std::vector<FSeat> Seats;FVector2D Walker;std::vector<Ecology::BermudaOrganicBeds::Point> Roots;};
    TMap<FIntPoint,FTile> Tiles;
    std::vector<FSource> Sources;
    TArray<TStrongObjectPtr<UStaticMesh>> Meshes;
    TStrongObjectPtr<UMaterialInstanceDynamic> Material;
    FStudioClovirenInteractionLease InteractionLease;
    FVector2D ActualOwnerWind=FVector2D::ZeroVector;
    FVector2D LastOwner=FVector2D::ZeroVector;
    bool WindBound=false,Dense=false,Meadow=false;
};
}
