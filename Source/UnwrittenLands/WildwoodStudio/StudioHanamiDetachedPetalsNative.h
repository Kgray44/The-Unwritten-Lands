#pragma once
#include "CoreMinimal.h"
#include "ForestArtNative.h"
class AIsland;
namespace Verdant::Zephyr::HanamiGround {struct FInitialGroundOwner;}
namespace WildwoodStudio {
struct TerrainSample;
class FStudioDetachedPetals;
bool HanamiCrownAirRasterExclusive(UWorld& World);
class FStudioDetachedPetals{
 struct FState;TUniquePtr<FState> State;
public:
 FStudioDetachedPetals();~FStudioDetachedPetals();
 bool Tick(AIsland& Owner,UPrimitiveComponent& Surface,const TMap<FIntPoint,TUniquePtr<ForestArt::FNativeTile>>& Crowns,
  const Verdant::Zephyr::HanamiGround::FInitialGroundOwner& Approved,const FVector& Walker,double Dt,double Now,
  TFunctionRef<TerrainSample(double,double)> Sample,TFunctionRef<bool(double,double,double&)> SurfaceCeiling);
 void End(AIsland& Owner);
};
}
