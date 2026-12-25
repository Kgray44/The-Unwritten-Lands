#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "Misc/App.h"
#include "../Radiance/Raster.h"
namespace WildwoodStudio {
// Bounded, private gameplay intervals. No screenshot or GPU readback inside
// the sampled windows. RHI timing is latest completed GPU timing, not a paired
// per-frame timestamp; report sample availability and actual observed scale.
struct FStudioTemporalMotionWindow
{
    FString Label;
    TArray<double> Wall,Game,Gpu;
    bool VelocityScope=true;
    uint64 StartFrame=0,PriorFrame=0;
    double Started=0.,Prior=0.,MinGust=0.,MaxGust=0.,MaxWind=0.,MaxYaw=0.;
    int32 Drops=0,RasterSamples=0,MinPrimaryX=MAX_int32,MinPrimaryY=MAX_int32,MaxPrimaryX=0,MaxPrimaryY=0;
    static bool ValidateVelocityScope();
    void Begin(const TCHAR* InLabel,double Now);
    bool Observe(double Now,double Gust,double Wind,double YawDelta,double WindX,double WindY);
    bool End(double Now,int32 MinimumFrames,double DistanceCm);
};
}
#endif
