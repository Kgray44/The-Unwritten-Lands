#pragma once

#include "CoreMinimal.h"
#include "ForestReading.h"

namespace Radiance
{
// Game thread. Last observed game-view dimensions in pixels, before UI.
// False means no current single-view sample. Never infer it from a preset.
#if UE_BUILD_DEVELOPMENT
void SetSteps(int32 Peak,int32 White);
float LastLuminance();
FForestReading SampleForest();
void StartRaster();
void StopRaster();
bool LastRaster(FIntPoint& Primary,FIntPoint& Output);
#if WITH_EDITOR
// Fresh renderer observation and exact asynchronous scene sample, same
// submitted epoch. Previous exposure is the engine history, not a promise.
struct FStudioTransportSample
{
    uint32 Epoch=0,Mask=0;uint64 EyeFrame=0;
    bool Fixed=false;float FixedEV=0.f,Pre=0.f,PreviousExposure=0.f,PreviousLuminance=0.f;
    FForestReading Scene;
};
bool ReadStudioTransport(uint32 ExpectedEpoch,FStudioTransportSample& Out);
#endif
#else
inline void SetSteps(int32,int32) {}
inline FForestReading SampleForest() { return {}; }
inline float LastLuminance() { return -1.f; }
inline void StartRaster() {}
inline void StopRaster() {}
inline bool LastRaster(FIntPoint& Primary,FIntPoint& Output)
{
    Primary=Output=FIntPoint::ZeroValue;
    return false;
}
#endif
}
