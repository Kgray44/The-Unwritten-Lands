#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "PipelineStateCache.h"
#include "RHIGlobals.h"

namespace Unwritten::Arrival
{
// For the optional Win64 Development game module only. All callbacks run
// on the game thread. No file writes, waits, priority changes or world access.
class FPipelineSampler final
{
    struct FReading
    {
        uint64 Us = 0;
        uint32 Tick = 0;
        int32 FileTasks = 0;
        int64 Requests = -1;
        FPSORuntimeCreationStats Runtime{};
        const TCHAR* Phase = nullptr;
    };

    FDelegateHandle FrameHandle, EngineHandle, PreHandle;
    FReading Samples[16]{};
    uint32 Frames = 0;
    int32 Used = 0;
    const double Start = FPlatformTime::Seconds();
    bool Invalid = false, Final = false, Closing = false;

    uint64 Elapsed() const
    {
        return static_cast<uint64>((FPlatformTime::Seconds() - Start) * 1000000.);
    }

    void Take(const TCHAR* Phase)
    {
        if (Invalid || Used >= static_cast<int32>(UE_ARRAY_COUNT(Samples)) || !GIsRHIInitialized || GUsingNullRHI)
        {
            Invalid = true;
            return;
        }
        auto& S = Samples[Used++];
        S.Us = Elapsed();
        S.Tick = Frames;
        S.Phase = Phase;
        S.FileTasks = PipelineStateCache::GetNumActivePipelinePrecompileTasks();
        if (PipelineStateCache::IsPSOPrecachingEnabled())
            S.Requests = PipelineStateCache::NumActivePrecacheRequests();
        S.Runtime = PipelineStateCache::GetPSORuntimeCreationStats();
    }

    void EndFrame()
    {
        check(IsInGameThread());
        if (Invalid) return;
        if (Closing || Final || ++Frames > 1024)
        {
            Invalid = true;
            return;
        }
        Final = IsEngineExitRequested();
        if (Final || Frames <= 4 || Frames % 32 == 0)
            Take(Final ? TEXT("final") : TEXT("sample"));
    }

    void EnginePreExit()
    {
        check(IsInGameThread());
        if (Closing || !Final || Used == 0) Invalid = true;
        Closing = true;
        Take(TEXT("engine"));
    }

    void PreExit()
    {
        // The engine has already drained pending tasks. Only read the stored
        // records and the monotonic clock here. Stop timing before logging.
        const uint64 Stop = Elapsed();
        check(IsInGameThread());
        if (Invalid || !Closing || !Final)
        {
            UE_LOG(LogTemp, Display, TEXT("GENESIS_PIPELINE INVALID"));
            return;
        }
        for (int32 Index = 0; Index < Used; ++Index)
        {
            const auto& S = Samples[Index];
            UE_LOG(LogTemp, Display, TEXT("GENESIS_PIPELINE phase=%s tick=%u us=%llu file=%d requests=%lld runtime=%u graphics=%u compute=%u precached=%u"),
                S.Phase, S.Tick, S.Us, S.FileTasks, S.Requests, S.Runtime.TotalPSOCreations,
                S.Runtime.GraphicsPSOHitches, S.Runtime.ComputePSOHitches, S.Runtime.PreviouslyPrecachedPSOHitches);
        }
        UE_LOG(LogTemp, Display, TEXT("GENESIS_PIPELINE end_us=%llu count=%d"), Stop, Used);
    }

public:
    static bool Requested()
    {
        const TCHAR* Args = FCommandLine::Get();
        return !IsRunningCommandlet() && FParse::Param(Args, TEXT("PipelineAudit"))
            && FParse::Param(Args, TEXT("unattended")) && FParse::Param(Args, TEXT("RenderOffscreen"))
            && FParse::Param(Args, TEXT("benchmark")) && FParse::Param(Args, TEXT("MeadowAudit"))
            && !FParse::Param(Args, TEXT("NullRHI"));
    }

    FPipelineSampler()
    {
        check(IsInGameThread());
        FrameHandle = FCoreDelegates::OnEndFrame.AddRaw(this, &FPipelineSampler::EndFrame);
        EngineHandle = FCoreDelegates::OnEnginePreExit.AddRaw(this, &FPipelineSampler::EnginePreExit);
        PreHandle = FCoreDelegates::OnPreExit.AddRaw(this, &FPipelineSampler::PreExit);
    }
    FPipelineSampler(const FPipelineSampler&) = delete;
    FPipelineSampler& operator=(const FPipelineSampler&) = delete;
    ~FPipelineSampler()
    {
        FCoreDelegates::OnEndFrame.Remove(FrameHandle);
        FCoreDelegates::OnEnginePreExit.Remove(EngineHandle);
        FCoreDelegates::OnPreExit.Remove(PreHandle);
    }
};
}
