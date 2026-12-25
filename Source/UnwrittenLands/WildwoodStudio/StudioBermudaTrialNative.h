#pragma once
#include "CoreMinimal.h"
#include "BermudaTerrainSeat.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
class AActor;class UPrimitiveComponent;class UStaticMesh;class UMaterialInterface;class UInstancedStaticMeshComponent;
namespace WildwoodStudio
{
struct FStudioBermudaBladeWitness {int32 Ordinal=INDEX_NONE;FVector Root=FVector::ZeroVector,Tip=FVector::ZeroVector;};
struct FStudioBermudaOpticalWitness {uint64 Id=0;FTransform Pose=FTransform::Identity;FBox Bounds=FBox(ForceInit);TArray<FStudioBermudaBladeWitness> Blades;};
// Actual registered instance render-buffer source geometry only, before WPO.
// Native pixels are a separate witness, never inferred from static root geometry.
bool ReadStudioBermudaOptical(AActor& Owner,uint64 Id,FStudioBermudaOpticalWitness& Out);
// Purely visual extra private near field. Canonical ForestArt plans and existing
// RootedContact remain untouched. World owner calls Remember only after actual
// normal tile registration, and Forget on actual retirement.
struct FStudioBermudaTrial
{
    bool Active=false,Failed=false;
    bool Begin(AActor& Owner,bool NativeCC0);
    void Remember(FIntPoint Key,bool Canopy,const ForestArt::TilePlan& Plan);
    void Forget(AActor& Owner,FIntPoint Key,bool Canopy);
    void Advance(AActor& Owner,UPrimitiveComponent& Surface,const FVector2D& WalkerM,const FVector2D& SpawnM,double SpawnYaw,double Now,uint64 Seed,
        const ForestArt::CrownMetrics& Metrics,const TFunction<ForestArt::Site(double,double)>& Sample);
    void End(AActor& Owner);
private:
    using FSeats=Ecology::BermudaSeat::Seat;
    using FPlan=Ecology::BermudaSeat::Plan;
    Ecology::BermudaSeat::RootSet RootData;
    TStrongObjectPtr<UStaticMesh> Mesh;
    TStrongObjectPtr<UMaterialInterface> Material;
    TMap<FIntPoint,std::vector<ForestArt::Placement>> NearCanonical,CanopyCanonical;
    TMap<FIntPoint,FPlan> Planned;
    struct FResident {TWeakObjectPtr<UInstancedStaticMeshComponent> Component;TArray<uint64> Ids;};
    TMap<FIntPoint,FResident> Resident;
    double NextUpdate=0.;
    bool MeasuredPacking=false;
    bool Register(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<FSeats>& Desired);
    void Retire(AActor& Owner,FIntPoint Key);
    void Fail(AActor& Owner,const TCHAR* Why);
};
}
