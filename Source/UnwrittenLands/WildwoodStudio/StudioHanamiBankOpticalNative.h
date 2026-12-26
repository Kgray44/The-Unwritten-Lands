#pragma once
#include "CoreMinimal.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
class AActor;
class UPrimitiveComponent;
namespace WildwoodStudio::BankOpticalNative {
struct FPhysicalPixel {bool Valid=false,Wet=false;double GroundZ=0.,WaterZ=0.,Rock=0.;};
// All input objects are the already registered native owner. This diagnostic
// creates only capture-local filtering, never an ACameraActor or a gameplay
// visibility/material/pose override.
bool Measure(AActor& Owner,UPrimitiveComponent& Tree,UPrimitiveComponent& Terrain,UPrimitiveComponent& Water,
    uint64 ExactId,const FVector& Root,double RootRadiusM,const FBox& TreeWorldBounds,const TArray<FBox>& OtherInstanceBounds,
    TFunctionRef<FPhysicalPixel(const FVector&)> Physical);
}
#endif
