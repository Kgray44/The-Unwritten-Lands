#pragma once

#include "CoreMinimal.h"

#if defined(UNWRITTEN_BUDGET_PROBE) && UNWRITTEN_BUDGET_PROBE
#include "ContentStreaming.h"
#include "DynamicRHI.h"
#include "ID3D12DynamicRHI.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Tasks/Task.h"
#include "DxgiReader.h"

namespace Unwritten::Memory
{
// Cached streamer gauges, in bytes. The manager does not publish the
// source timestamp here. Do not use them as an instantaneous residency total.
struct FStreamReading
{
    static FStreamGauges Read()
    {
        FStreamGauges Out;
        auto* Collection = IStreamingManager::Get_Concurrent();
        if (!Collection || !Collection->IsTextureStreamingEnabled()) return Out;
        const auto& Manager = Collection->GetRenderAssetStreamingManager();
        const int64 PoolSize = Manager.GetPoolSize();
        if (PoolSize > 0) Out.Pool = PoolSize;
#if STATS
        const int64 RequiredSize = Manager.GetRequiredPoolSize();
        if (RequiredSize > 0)
        {
            Out.Required = RequiredSize;
            const double CachedBytes = Manager.GetCachedMips();
            if (FMath::IsFinite(CachedBytes) && CachedBytes >= 0.) Out.Cached = CachedBytes;
            const int64 OverBudget = Manager.GetMemoryOverBudget();
            if (OverBudget >= 0) Out.Over = OverBudget;
        }
#endif
        return Out;
    }
};

// One process-wide instance in the review module. All methods except
// the detached worker run on the game thread. No render command or fence.
class FEngineBudget final
{
    TSharedPtr<FDxgiReader, ESPMode::ThreadSafe> Reader;
    UE::Tasks::TTask<FReply> Task;
    FBudgetWindow Window;
    FStreamGauges Stream;
    uint32 Dispatched{};
    bool Paired{};
    bool Active{};
    bool Disabled{};
    uint64 RecordingId{};

    bool BindAdapter()
    {
        if (GRHIGlobals.IsRHIInitialized && GDynamicRHI &&
            RHIGetInterfaceType() == ERHIInterfaceType::D3D12 && GNumExplicitGPUsForRendering == 1)
        {
            const auto Descs = GetID3D12DynamicRHI()->RHIGetAdapterDescs();
            if (Descs.Num() == 1 && Descs[0].NumDeviceNodes == 1)
            {
                const auto Id = Descs[0].Desc.AdapterLuid;
                if (!Reader) Reader = MakeShared<FDxgiReader, ESPMode::ThreadSafe>(Id);
                if (Reader->Matches(Id)) return true;
            }
        }
        Disabled = true;
        Window.Stop();
        UE_LOG(LogTemp, Display, TEXT("GENESIS_BUDGET unavailable adapter"));
        return false;
    }

    void Publish(const FReply& Reply)
    {
        const auto* Row = Window.Publish(Reply, FPlatformTime::Seconds(), GFrameCounter, Stream);
        if (!Row || !Paired) return;
        const auto& R = Row->Query;
        CSV_CUSTOM_STAT_GLOBAL(GenesisBudgetCollect, static_cast<int32>(R.Request.Sequence), ECsvCustomStatOp::Set);
        if (!Row->TimingValid || Row->Expired)
        {
            UE_LOG(LogTemp, Display, TEXT("GENESIS_BUDGET dropped seq=%llu"), R.Request.Sequence);
            return;
        }
        UE_LOG(LogTemp, Display,
            TEXT("GENESIS_BUDGET seq=%llu dispatch=%llu collect=%llu queue_ms=%.4f query_ms=%.4f lag_ms=%.4f ")
            TEXT("local=%llu budget=%llu nonlocal=%llu system_budget=%llu pool=%lld required=%lld cached=%.0f over=%lld pressure=%d"),
            R.Request.Sequence, R.Request.DispatchFrame, Row->CollectFrame,
            1000.*(R.Started-R.Request.Dispatched), 1000.*(R.Finished-R.Started), 1000.*(Row->Collected-R.Finished),
            R.Local.Used, R.Local.Budget, R.Nonlocal.Used, R.Nonlocal.Budget,
            Stream.Pool, Stream.Required, Stream.Cached, Stream.Over, static_cast<int32>(Row->Pressure));
    }

public:
    // Registration is opt-in even for a recording Wayfinder session.
    bool Configure()
    {
        check(IsInGameThread());
        const TCHAR* Args = FCommandLine::Get();
        if (IsRunningCommandlet() || !FParse::Param(Args, TEXT("BudgetProbe"))) return false;
#if WITH_EDITOR
        Paired = GIsEditor && FParse::Param(Args, TEXT("unattended")) &&
                 FParse::Param(Args, TEXT("CompanionTest")) && FParse::Param(Args, TEXT("PairAudit"));
#endif
        return Paired || !GIsEditor;
    }

    void Tick(uint64 CaptureId)
    {
        check(IsInGameThread());
        if (Disabled || IsEngineExitRequested()) return;
        if (!GRHIGlobals.IsRHIInitialized || !GDynamicRHI)
        {
            if (Reader) BindAdapter(); // After binding, loss invalidates the whole stream.
            return;
        }
        const bool Wanted = Paired || CaptureId != 0;
        if (Active && !Paired && RecordingId != CaptureId)
        {
            Window.Stop();
            Active = false;
        }
        if (Task.IsValid() && Task.IsCompleted())
        {
            if (Active && BindAdapter()) Publish(Task.GetResult());
            Task = {};
        }
        if (!Wanted || Task.IsValid() || Disabled) return;
        if (Paired && Dispatched >= 120)
        {
            UE_LOG(LogTemp, Display, TEXT("GENESIS_BUDGET capped"));
            Disabled = true;
            Window.Stop();
            return;
        }
        if (!Active)
        {
            Window.Start();
            Active = true;
            RecordingId = CaptureId;
            if (Paired) UE_LOG(LogTemp, Display, TEXT("GENESIS_BUDGET begin"));
        }
        const auto Request = Window.Begin(FPlatformTime::Seconds(), GFrameCounter);
        if (!Request) return;
        TRACE_CPUPROFILER_EVENT_SCOPE(Observatory_BudgetDispatch);
        if (!BindAdapter()) return;
        if (Paired)
        {
            ++Dispatched;
            CSV_CUSTOM_STAT_GLOBAL(GenesisBudgetDispatch, static_cast<int32>(Request->Sequence), ECsvCustomStatOp::Set);
        }
        Stream = FStreamReading::Read();
        Task = UE::Tasks::Launch(TEXT("Observatory.DXGI"),
            [Source=Reader, Work=*Request]() {
                TRACE_CPUPROFILER_EVENT_SCOPE(Observatory_DXGI);
                return Source->Collect(Work, [] { return FPlatformTime::Seconds(); });
            }, UE::Tasks::ETaskPriority::BackgroundNormal);
    }

    // Copy on the game thread only. Never retain the internal array or
    // a pointer to the owner in a menu, an async task or an overlay.
    TOptional<FObservation> Current(uint64 CaptureId) const
    {
        check(IsInGameThread());
        if (!Paired && (!CaptureId || RecordingId != CaptureId)) return {};
        if (const auto* Result = Window.Current(FPlatformTime::Seconds())) return *Result;
        return {};
    }

    void Shutdown()
    {
        check(IsInGameThread());
        if (Paired && Active)
            UE_LOG(LogTemp, Display, TEXT("GENESIS_BUDGET end outstanding=%d"), int32(Task.IsValid()));
        Active = false;
        Disabled = true;
        Window.Stop();
        // Only module teardown can wait, after removing the delegate.
        if (Task.IsValid()) { Task.Wait(); Task = {}; }
        Reader.Reset();
    }
};
}
#endif
