#pragma once
// Private editor-only diagnostic. UE RenderTimer values are the latest
// engine-published cycle counters, not an asserted same-frame GPU timeline.
#include "RenderTimer.h"
#include "HAL/PlatformTime.h"
#include "CoreMinimal.h"

class FStudioHanamiFrameAttribution
{
    struct FFrame
    {
        uint64 Frame=0,Previous=0; int32 Leg=0;
        double Wall=0.,Delta=0.;
        uint32 Game=0,GameWait=0,GameCritical=0,Render=0,RenderWait=0,RenderCritical=0,RHI=0,Swap=0,GPU=0;
    };
    static constexpr int32 Cap=8192;
    TArray<FFrame> Samples; bool Enabled=false,Overflow=false,Flushed=false;int32 Group=0;
public:
    void Begin(bool InEnabled,int32 InGroup=0)
    {
        Enabled=InEnabled;Group=InGroup;Overflow=false;Flushed=false;Samples.Reset();
        if(Enabled)Samples.Reserve(Cap);
    }
    void Add(uint64 Frame,uint64 Previous,int32 Leg,double Wall,double Delta,uint32 GPU)
    {
        if(!Enabled)return;
        if(Samples.Num()>=Cap){Overflow=true;return;}
        FFrame S;S.Frame=Frame;S.Previous=Previous;S.Leg=Leg;S.Wall=Wall;S.Delta=Delta;
        S.Game=GGameThreadTime;S.GameWait=GGameThreadWaitTime;S.GameCritical=GGameThreadTimeCriticalPath;
        S.Render=GRenderThreadTime;S.RenderWait=GRenderThreadWaitTime;S.RenderCritical=GRenderThreadTimeCriticalPath;
        S.RHI=GRHIThreadTime;S.Swap=GSwapBufferTime;S.GPU=GPU;
        Samples.Add(S);
    }
    FORCENOINLINE void Flush()
    {
        if(!Enabled||Flushed)return;Flushed=true;
        // Only after measured route ended/aborted: never synchronous log IO per frame.
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FRAME_ATTRIBUTION_BEGIN rows=%d cap=%d overflow=%d group=%d counters=latest_engine_published_cycles no_exact_gpu_frame_association=1 deferred=1"),Samples.Num(),Cap,int32(Overflow),Group);
        for(const FFrame& S:Samples){
            UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FRAME_ATTRIBUTION frame=%llu previous=%llu group=%d leg=%d wall_ms=%.6f engine_dt_ms=%.6f game_active_ms=%.6f game_wait_ms=%.6f game_critical_ms=%.6f render_active_ms=%.6f render_wait_ms=%.6f render_critical_ms=%.6f rhi_active_ms=%.6f swap_ms=%.6f gpu_latest_ms=%.6f"),
                S.Frame,S.Previous,Group,S.Leg,S.Wall,S.Delta,FPlatformTime::ToMilliseconds(S.Game),FPlatformTime::ToMilliseconds(S.GameWait),FPlatformTime::ToMilliseconds(S.GameCritical),FPlatformTime::ToMilliseconds(S.Render),FPlatformTime::ToMilliseconds(S.RenderWait),FPlatformTime::ToMilliseconds(S.RenderCritical),FPlatformTime::ToMilliseconds(S.RHI),FPlatformTime::ToMilliseconds(S.Swap),FPlatformTime::ToMilliseconds(S.GPU));
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_FRAME_ATTRIBUTION_END rows=%d overflow=%d group=%d release=0"),Samples.Num(),int32(Overflow),Group);
    }
};
