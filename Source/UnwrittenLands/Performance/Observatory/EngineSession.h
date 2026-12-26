#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "FrameWindow.h"
#include "UnitObserver.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/CoreDelegates.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/MiscTrace.h"
#include "Tasks/Task.h"

namespace Unwritten::Observatory
{
// Explicit lifetime in the integrating module. No global object, keys, UI,
// file writes or delegate until Core starts one session on the game thread.
class FEngineSession final
{
public:
    FEngineSession() = default;
    FEngineSession(const FEngineSession&) = delete;
    FEngineSession& operator=(const FEngineSession&) = delete;
    ~FEngineSession() { Stop(); }

    bool Start(double TargetMs,bool bCaptureUnitTimings=false)
    {
        check(IsInGameThread());
        if (!Window.Start(EClock::EngineEndFrame, TargetMs)) return false;
        ++CaptureGeneration;
        CaptureUnits=bCaptureUnitTimings;
        LastSeconds.Reset();
        EpochSeconds.Reset();
        Markers = 0;
        NextMemorySeconds = 0;
        Handle = FCoreDelegates::OnEndFrame.AddRaw(this, &FEngineSession::EndFrame);
        TRACE_BOOKMARK(TEXT("Observatory.Start"));
        return true;
    }

    void Stop()
    {
        if (!Window.Active()) return;
        check(IsInGameThread());
        FCoreDelegates::OnEndFrame.Remove(Handle);
        Handle.Reset();
        Window.Stop();
        UnitObserver.Detach();CaptureUnits=false;
        TRACE_BOOKMARK(TEXT("Observatory.Stop"));
        // Drain the one possible platform query before module unload. It
        // captures neither this session nor a UObject and never calls back.
        if (Memory.IsValid()) { Memory.Wait(); Memory = {}; }
    }

    void Mark(EMarker Event)
    {
        check(IsInGameThread());
        if (!Window.Active() || !LastSeconds.IsSet()) return;
        Markers |= static_cast<std::uint32_t>(Event);
        TRACE_BOOKMARK(TEXT("Observatory.Event %u"), static_cast<uint32>(Event));
    }

    bool Observe(ECounter Key, double Value)
    {
        check(IsInGameThread());
        return Window.Observe(Key, Value);
    }

    uint64 Generation() const {check(IsInGameThread());return CaptureGeneration;}

    const FFrameWindow& Read() const
    {
        check(IsInGameThread());
        return Window;
    }

    TOptional<double> NowMs() const
    {
        check(IsInGameThread());
        if (!EpochSeconds.IsSet()) return {};
        return 1000.0 * (FPlatformTime::Seconds() - EpochSeconds.GetValue());
    }

private:
    FUnitObserver UnitObserver;
    uint64 CaptureGeneration=0;bool CaptureUnits=false;

    void EndFrame()
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(Observatory_EndFrame);
        const double Now = FPlatformTime::Seconds();
        if (LastSeconds.IsSet())
        {
            FInterval Frame;
            Frame.Milliseconds = 1000.0 * (Now - LastSeconds.GetValue());
            Frame.Markers = Markers;
            if(CaptureUnits)UnitObserver.Collect(Frame);
            if (Window.Push(Frame) && Frame.Milliseconds > 33.3)
            {
                TRACE_BOOKMARK(TEXT("Observatory.Hitch %.3f ms events=%u"), Frame.Milliseconds, Markers);
            }
            SampleMemory(Now);
        }
        else EpochSeconds = Now;
        LastSeconds = Now;
        Markers = 0;
    }

    void SampleMemory(double Now)
    {
#if PLATFORM_WINDOWS
        if (Memory.IsValid() && Memory.IsCompleted())
        {
            const auto& Stats = Memory.GetResult();
            if (Stats.TotalPhysical && Stats.TotalPhysical >= Stats.AvailablePhysical)
            {
                Window.Observe(ECounter::TotalRamBytes, static_cast<double>(Stats.TotalPhysical), ESource::WindowsMemory);
                Window.Observe(ECounter::AvailableRamBytes, static_cast<double>(Stats.AvailablePhysical), ESource::WindowsMemory);
            }
            if (Stats.UsedPhysical)
                Window.Observe(ECounter::ProcessResidentBytes, static_cast<double>(Stats.UsedPhysical), ESource::WindowsMemory);
            if (Stats.UsedVirtual)
                Window.Observe(ECounter::ProcessCommitBytes, static_cast<double>(Stats.UsedVirtual), ESource::WindowsMemory);
            Memory = {};
        }
        if (!Memory.IsValid() && Now >= NextMemorySeconds)
        {
            NextMemorySeconds = Now + 1.;
            Memory = UE::Tasks::Launch(TEXT("Observatory.Memory"),
                [] { return FPlatformMemory::GetStats(); }, UE::Tasks::ETaskPriority::BackgroundNormal);
        }
#endif
    }

    FDelegateHandle Handle;
    FFrameWindow Window;
    TOptional<double> LastSeconds, EpochSeconds;
    std::uint32_t Markers = 0;
    UE::Tasks::TTask<FPlatformMemoryStats> Memory;
    double NextMemorySeconds = 0;
};
}
#endif
