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
    double CpuMs{};
};

// Game thread, one handle per island. Null material or zero budget disables.
FStats Update(TSharedPtr<FLocal>& Local,AIsland& Island,double Time,float DeltaSeconds,
              UMaterialInterface* Material,int32 VisibleBudget=24);
void Brush(const TSharedPtr<FLocal>& Local,FVector PointCm,FVector Heading,double Pressure);
void Release(TSharedPtr<FLocal>& Local);
}
