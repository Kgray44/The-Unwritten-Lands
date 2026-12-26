#pragma once
#include "CoreMinimal.h"

class AIsland;
class UMaterialInterface;
class UProceduralMeshComponent;

namespace Verdant::Zephyr
{
struct FLocal;
struct FStats
{
    int32 ParentReads{},Emitted{},Contacts{},Alive{},Resting{},Floating{},Visible{},SubmittedTriangles{};
    // Types submitted to the local batch, before occlusion and clipping.
    uint32 AirKinds{},WaterKinds{},RestKinds{};
    double CpuMs{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // One new contact on a submitted fan. World metres, m/s and blade length.
    uint64 LeafParent{};
    uint32 LeafSlot{};
    FVector2D LeafXY{},LeafVelocity{};
    double LeafLength{};
#endif
};

// Game thread, one handle per island. Null material or zero budget disables.
// SeatProfiles is in frozen Parent(index) order. Each element is the index
// of the actual display in Arbor::ShedPoints::Forms, or 255 if unavailable.
FStats Update(TSharedPtr<FLocal>& Local,AIsland& Island,double Time,float DeltaSeconds,
              UMaterialInterface* Material,int32 VisibleBudget,const TArray<uint8>& SeatProfiles);
void Brush(const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double Pressure);
#define VERDANT_ZEPHYR_PLANT 1
// Once per local grounded plant, using the same sole event as PlayPlant.
unsigned Plant(AIsland& Island,const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double SpeedCmS,double Landing,double DepthCm,double SoleWetness,double Time);
#define VERDANT_ZEPHYR_BLOOM 1
// Optional registered lupine flower joins in island-local centimetres.
void Bloom(AIsland& Island,UProceduralMeshComponent* Mesh,FVector BudLocalCm);
void Release(TSharedPtr<FLocal>& Local);
}
