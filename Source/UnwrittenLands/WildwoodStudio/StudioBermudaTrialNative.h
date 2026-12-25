#pragma once
#include "CoreMinimal.h"
#include "BermudaTerrainSeat.h"
#include "BermudaMicroPatch.h"
#include "BermudaFeatheredBeds.h"
#include "OpenBladeGap.h"
#include "BermudaMediumSwardPilot.h"
#include "BermudaConformingSward.h"
#include "StudioVendorGrassTrialNative.h"
#include "UObject/StrongObjectPtr.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
class AActor;class UPrimitiveComponent;class UStaticMesh;class UMaterialInterface;class UInstancedStaticMeshComponent;class UStaticMeshComponent;
namespace WildwoodStudio
{
struct FStudioBermudaBladeWitness {int32 Ordinal=INDEX_NONE;FVector Root=FVector::ZeroVector,Tip=FVector::ZeroVector;};
struct FStudioBermudaOpticalWitness {uint64 Id=0;FTransform Pose=FTransform::Identity;FBox Bounds=FBox(ForceInit);TArray<FStudioBermudaBladeWitness> Blades;};
// Actual registered instance render-buffer source geometry only, before WPO.
// Native pixels are a separate witness, never inferred from static root geometry.
bool ReadStudioBermudaOptical(AActor& Owner,uint64 Id,FStudioBermudaOpticalWitness& Out);
// Original native mesh source/packed-render fresh metadata + actual instance transform, not runtime CPU buffer.
bool ReadStudioOpenBladeOptical(AActor& Owner,uint64 Id,FStudioBermudaOpticalWitness& Out);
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
        const ForestArt::CrownMetrics& Metrics,const TFunction<ForestArt::Site(double,double)>& Sample,const FVector2D& WindOwner);
    void End(AActor& Owner);
    bool AdvanceVendorInteraction(AActor& Owner){if(!Active||Failed||!VendorGrass)return true;if(VendorGrassTrial.AdvanceInteraction())return true;Fail(Owner,TEXT("vendor interaction ownership conflict"));return false;}
    bool VendorInteractionPatch(const FVector2D& NearM,uint64 Wanted,FStudioVendorInteractionPatch& Out)const{return Active&&!Failed&&VendorGrass&&VendorGrassTrial.InteractionPatch(NearM,Wanted,Out);}
    bool VendorWitness(const FVector2D& M,int32 Station)const{return !VendorGrass||(!Failed&&VendorGrassTrial.Witness(M,Station));}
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
    bool MeasuredPacking=false,MicroPacking=false,OrganicBeds=false,FeatheredBeds=false;
    bool VendorGrass=false,VendorGrassDense=false,VendorGrassMeadow=false;FStudioVendorGrassTrial VendorGrassTrial;TSet<FIntPoint> VendorInvalid;
    Ecology::BermudaMicroPatch::Source MicroData;
    Ecology::BermudaFeatheredBeds::Source FeatheredData;
    std::array<TStrongObjectPtr<UStaticMesh>,Ecology::BermudaFeatheredBeds::Parts> MicroMeshes;
    unsigned VariantCount()const{return FeatheredBeds?Ecology::BermudaFeatheredBeds::Parts:Ecology::BermudaMicroPatch::Parts;}
    const Ecology::BermudaMicroPatch::SourcePart& ActivePart(unsigned V)const{return FeatheredBeds?FeatheredData.Mesh[V]:MicroData.Part[V];}
    bool BeginFeathered(const FString& Dir);
    bool MediumSward=false,ConformingSward=false;
    using ConformingMesh=Ecology::BermudaConformingSward::Mesh;
    std::array<Ecology::BermudaConformingSward::Source,Ecology::BermudaMediumSwardPilot::Parts> ConformingSource;
    struct FConformingResident{TWeakObjectPtr<UStaticMeshComponent> Component;TStrongObjectPtr<UStaticMesh> Art;FIntPoint Tile;FVector2D Center;FTransform Pose;std::vector<Ecology::BermudaConformingSward::RootSeat> Roots;unsigned Triangles=0;};
    TMap<uint64,FConformingResident> ConformingResident;
    TSet<FIntPoint> ConformingInvalid;bool ConformingIndexDirty=false;
    void RetireConforming(AActor& Owner,uint64 Id);
    bool RegisterConforming(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,uint64 Id,const FVector2D& Center,const ConformingMesh& MeshData);
    bool CullConforming(AActor& Owner,const FVector2D& WalkerM,FIntPoint Focus);
    Ecology::BermudaMediumSwardPilot::Source MediumData;
    std::array<TStrongObjectPtr<UStaticMesh>,Ecology::BermudaMediumSwardPilot::Parts> MediumMeshes;
    TStrongObjectPtr<UMaterialInterface> MediumMaterial;
    TMap<FIntPoint,std::vector<Ecology::BermudaMediumSwardPilot::Candidate>> MediumCandidates;
    TMap<FIntPoint,std::vector<Ecology::BermudaMicroPatch::Seat>> MediumSeats;
    TMap<FIntPoint,TSet<uint64>> MediumTried;
    struct FMediumResident {TWeakObjectPtr<UInstancedStaticMeshComponent> Component;Ecology::BermudaMicroPatch::Seat Seat;};
    TMap<uint64,FMediumResident> MediumResident;
    bool MediumRootIndexDirty=false;
    bool BeginMedium(const FString& Dir);
    void RetireMedium(AActor& Owner,uint64 Id);
    bool RegisterMedium(AActor& Owner,UPrimitiveComponent& Surface,const Ecology::BermudaMicroPatch::Seat& Seat);
    bool AdvanceMedium(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Focus,const FVector2D& WalkerM);
    bool OpenBlades=false;
    Ecology::OpenBladeGap::Source OpenData;
    std::array<TStrongObjectPtr<UStaticMesh>,Ecology::OpenBladeGap::Parts> OpenMeshes;
    TStrongObjectPtr<UMaterialInterface> OpenMaterial;
    TMap<FIntPoint,Ecology::OpenBladeGap::Plan> OpenPlanned;
    struct FOpenResident{std::array<FResident,Ecology::OpenBladeGap::Parts> Parts;};
    TMap<FIntPoint,FOpenResident> OpenResident;
    uint64 LastMixedRootFingerprint=0;
    bool BeginOpenBlades(const FString& Dir);
    void RetireOpenBlades(AActor& Owner,FIntPoint Key);
    bool RegisterOpenBlades(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<Ecology::OpenBladeGap::Unit>& Desired);
    bool AdvanceOpenBlades(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Focus,const FVector2D& WalkerM,uint64 MicroFingerprint);
    TMap<FIntPoint,Ecology::BermudaMicroPatch::Plan> MicroPlanned;
    struct FMicroResident {std::array<FResident,Ecology::BermudaFeatheredBeds::Parts> Parts;};
    TMap<FIntPoint,FMicroResident> MicroResident;
    bool BeginMicro(AActor& Owner,const FString& Dir);
    void RetireMicro(AActor& Owner,FIntPoint Key);
    bool RegisterMicro(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<Ecology::BermudaMicroPatch::Seat>& Desired);
    void AdvanceMicro(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Focus,const FVector2D& WalkerM);
    bool Register(AActor& Owner,UPrimitiveComponent& Surface,FIntPoint Key,const std::vector<FSeats>& Desired);
    void Retire(AActor& Owner,FIntPoint Key);
    void Fail(AActor& Owner,const TCHAR* Why);
};
}
