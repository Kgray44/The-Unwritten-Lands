#pragma once
#include "CoreMinimal.h"
#include "VendorGrassSources.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
class AActor;class UPrimitiveComponent;class UInstancedStaticMeshComponent;
namespace WildwoodStudio
{
struct FStudioClovirenBladeMark {int32 Ordinal=INDEX_NONE;FVector Root=FVector::ZeroVector,Tip=FVector::ZeroVector;double OffsetCM=0.;};
struct FStudioClovirenBladeOpticalWitness {uint64 Id=0;FTransform Pose=FTransform::Identity;FBox Bounds=FBox(ForceInit);TArray<FStudioClovirenBladeMark> Blades;TWeakObjectPtr<UMaterialInstanceDynamic> MID;bool SeatingEnabled=false;float WindDirection=0.f,WindAmplitude=0.f;};
bool ReadStudioClovirenBladeOptical(AActor& Owner,uint64 Id,FStudioClovirenBladeOpticalWitness& Out);
bool SetStudioClovirenBladeSeating(AActor& Owner,uint64 Id,bool Enabled);
struct FStudioVendorGrassTrial
{
    bool Begin(AActor& Owner,const FString& Dir,bool DenseRequested,bool MeadowRequested=false,bool ConformRequested=false);
    bool AdvanceWind(const FVector2D& WindOwner);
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
    TStrongObjectPtr<UMaterialInstanceDynamic> Material,ConformingMaterial;
    TArray<bool> ConformingVariants;
    FVector2D LastOwner=FVector2D::ZeroVector;
    bool WindBound=false,Dense=false,Meadow=false,Conforming=false;
};
}
