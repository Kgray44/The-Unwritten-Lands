#pragma once
#include "CoreMinimal.h"
class AIsland;
class UHierarchicalInstancedStaticMeshComponent;

namespace Verdant::Arbor
{
struct FSpruceStand;
TSharedPtr<FSpruceStand> Start(AIsland& Island,UHierarchicalInstancedStaticMeshComponent* Stock,bool Control,bool NewRoots);
// Values already sampled and scaled by the owning Landscape palette.
void Refresh(TSharedPtr<FSpruceStand>& Stand,const FLinearColor& Wind,float Epoch,float Response,float Wetness);
void Retire(TSharedPtr<FSpruceStand>& Stand);
}
