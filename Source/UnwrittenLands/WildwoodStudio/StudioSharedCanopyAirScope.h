#pragma once
#include "HanamiSharedCanopyAir.h"
#include "StudioHanamiPreview02Native.h"
class AIsland;
namespace WildwoodStudio {
inline bool SharedCanopyAirRequested(){
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
 return HanamiPreview02ArtOverhaul()&&(HanamiPreview05Owner()||HanamiPreview02GroupedScope())&&HanamiOwnerProductionFlag(TEXT("StudioHanamiPreview02SharedCanopyAir"));
#else
 return false;
#endif
}
SharedCanopyAir::Sample ReadStudioCanopyAir(const AIsland& Island,double LocalX,double LocalY);
}
