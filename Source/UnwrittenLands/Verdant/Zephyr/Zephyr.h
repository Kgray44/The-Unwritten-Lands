#pragma once
#include "CoreMinimal.h"

class AIsland;
class UMaterialInterface;

namespace Verdant::Zephyr
{
struct FLocal;
struct FStats
{
    int32 ParentReads{},Emitted{},Contacts{},Alive{},Resting{},Floating{},Visible{},SubmittedTriangles{};
    // Types submitted to the local batch, before occlusion and clipping.
    uint32 AirKinds{},WaterKinds{},RestKinds{};
    double CpuMs{};
};

// Game thread, one handle per island. Null material or zero budget disables.
// SeatProfiles is in frozen Parent(index) order. Each element is the index
// of the actual display in Arbor::ShedPoints::Forms, or 255 if unavailable.
FStats Update(TSharedPtr<FLocal>& Local,AIsland& Island,double Time,float DeltaSeconds,
              UMaterialInterface* Material,int32 VisibleBudget,const TArray<uint8>& SeatProfiles);
void Brush(const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double Pressure);
void Release(TSharedPtr<FLocal>& Local);
}
