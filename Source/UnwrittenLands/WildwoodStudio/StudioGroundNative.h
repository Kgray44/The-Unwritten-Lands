#pragma once
class UMaterialInterface;
#include "Containers/UnrealString.h"

namespace WildwoodStudio
{
// UV0 = world XY cm / 200; geometric normal/tangent from the physical mesh.
// Linear vertex color R moisture, G canopy potential, B rock potential,
// A exposure, all [0,1]. Nothing in this material changes geometry/collision.
UMaterialInterface* GroundMaterial();
bool GroundTextureReadback(UMaterialInterface* Current,const FString& Stage,bool Log);
}
