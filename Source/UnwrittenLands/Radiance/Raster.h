#pragma once

#include "CoreMinimal.h"

namespace Radiance
{
// Game thread. Last observed game-view dimensions in pixels, before UI.
// False means no current single-view sample. Never infer it from a preset.
#if UE_BUILD_DEVELOPMENT
void StartRaster();
void StopRaster();
bool LastRaster(FIntPoint& Primary,FIntPoint& Output);
#else
inline void StartRaster() {}
inline void StopRaster() {}
inline bool LastRaster(FIntPoint& Primary,FIntPoint& Output)
{
    Primary=Output=FIntPoint::ZeroValue;
    return false;
}
#endif
}
