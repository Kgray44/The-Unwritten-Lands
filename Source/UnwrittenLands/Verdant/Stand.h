#pragma once
#include "CoreMinimal.h"
class AIsland;
class UHierarchicalInstancedStaticMeshComponent;

namespace Verdant::Arbor
{
struct FSpruceStand;
// Indexed in the existing, time-sliced root survey. Every entry is a visual
// choice at a fixed physical transform, including explicit original firs.
uint8 ForestForm(const AIsland& Island,const FTransform& Pose);
TSharedPtr<FSpruceStand> Start(AIsland& Island,UHierarchicalInstancedStaticMeshComponent* Stock,bool Control,bool NewRoots,TArray<uint8>&& Forest);
// Values already sampled and scaled by the owning Landscape palette.
void Refresh(TSharedPtr<FSpruceStand>& Stand,const FLinearColor& Wind,float Epoch,float Response,float Wetness);
void Retire(TSharedPtr<FSpruceStand>& Stand);
}
