#pragma once
#include "CoreMinimal.h"
class AIsland;
class UHierarchicalInstancedStaticMeshComponent;

namespace Verdant::Arbor
{
struct FSpruceStand;
TSharedPtr<FSpruceStand> Start(AIsland& Island,UHierarchicalInstancedStaticMeshComponent* Stock,bool Control);
void Refresh(TSharedPtr<FSpruceStand>& Stand);
void Retire(TSharedPtr<FSpruceStand>& Stand);
}
