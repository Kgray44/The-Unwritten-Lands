#pragma once
#include "CoreMinimal.h"
#include "ProfilingDebugging/CsvProfiler.h"

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT && CSV_PROFILER && !CSV_PROFILER_MINIMAL && !CSV_PROFILER_USE_CUSTOM_FRAME_TIMINGS
#include "EngineViews.h"
#include "ViewInterval.h"
#include "Engine/Engine.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"

namespace Unwritten::Observatory
{
// One disposable, unattended editor process and one explicitly selected
// paired capture. Only the two journals are touched by the render thread.
class FViewCapture final
{
    FViewInterval Span;
    FEngineViews::FHandle Host, Peer;
    FDelegateHandle First, Row, Requested, End, Retry;
    FCsvProfiler* Profiler = nullptr;
    FGuid CaptureId;
    int32 Retries = 0;
    bool Started = false;
    bool Done = false;

    void Retire()
    {
        if (Retry.IsValid())
        {
            FCoreDelegates::OnBeginFrame.Remove(Retry);
            Retry.Reset();
        }
        Host.Reset();
        Peer.Reset();
    }

    void Fail()
    {
        if (!Done)
        {
            UE_LOG(LogTemp, Display, TEXT("GENESIS_VIEW_AUDIT incomplete"));
            Done = true;
            Retire();
        }
    }

    bool SameCapture() const
    {
        return Started && !Done && CaptureId.IsValid() && Profiler->GetCsvID() == CaptureId;
    }

    void OnFirst()
    {
        check(IsInGameThread());
        if (Started || Done)
        {
            UE_LOG(LogTemp, Display, TEXT("GENESIS_VIEW_AUDIT repeated"));
            Fail();
            return;
        }
        Started = true;
        CaptureId = Profiler->GetCsvID();
        if (!GEngine || !SameCapture() || !Span.Begin(GFrameCounter, Profiler->GetCaptureFrameNumber()))
            return Fail();

        for (const FWorldContext& Context : GEngine->GetWorldContexts())
        {
            if (Context.WorldType != EWorldType::PIE) continue;
            UWorld* World = Context.World();
            if (!World) return Fail();
            const auto Mode = World->GetNetMode();
            if (Mode != NM_ListenServer && Mode != NM_Client) return Fail();
            auto& Handle = Mode == NM_ListenServer ? Host : Peer;
            if (Handle) return Fail();
            Handle = FEngineViews::Attach(World, Mode == NM_ListenServer ? EViewRole::Host : EViewRole::Peer);
            if (!Handle) return Fail();
        }
        if (!Host || !Peer) return Fail();
        UE_LOG(LogTemp, Display, TEXT("GENESIS_VIEW_AUDIT begin roles=2 trim=5"));
    }

    void OnRow()
    {
        check(IsInGameThread());
        const int32 Index = Profiler->GetCaptureFrameNumber();
        if (!SameCapture() || !Span.EndFrame(GFrameCounter, Index)) return Fail();
        // The extra GT callback publishes the prior CSV stat. Offline
        // verification requires exactly 1..N and the independent row count.
        CSV_CUSTOM_STAT_GLOBAL(ULViewOrdinal, Index+1, ECsvCustomStatOp::Set);
    }

    void OnRequest()
    {
        check(IsInGameThread());
        if (!SameCapture() || !Span.StopRequested(GFrameCounter, Profiler->GetCaptureFrameNumber()))
            Fail();
    }

    static void Emit(const TCHAR* Role, const FViewReport& Report, const FCameraRange& Range)
    {
        const auto& L = Report.Layout;
        UE_LOG(LogTemp, Display, TEXT("GENESIS_VIEW_AUDIT role=%s n=%u view=%dx%d output=%dx%d@%d,%d raster=%dx%d@%d,%d secondary=%.9f primary=%u filter=%u aa=%u screen=%u cuts=%u changes=%u unknown=%u fov=%.5f,%.5f"),
            Role, Report.Samples, L.ViewX, L.ViewY, L.OutputX, L.OutputY, L.OutputLeft, L.OutputTop,
            L.RasterX, L.RasterY, L.RasterLeft, L.RasterTop, double(L.SecondaryFraction),
            uint32(L.PrimaryMethod), uint32(L.SecondaryMethod), uint32(L.AA), uint32(L.ScreenPercentage),
            Report.Cuts, Report.KeyChanges, Range.UnknownKeys, double(Range.MinFov), double(Range.MaxFov));
    }

    void Collect()
    {
        check(IsInGameThread());
        if (Done) return;
        FPairedRaster Report;
        const auto Status = Span.Inspect(Host->Read(), Peer->Read(), Report);
        if (Status == EViewStatus::Pending && Retries++ < 8)
        {
            if (!Retry.IsValid()) Retry = FCoreDelegates::OnBeginFrame.AddRaw(this, &FViewCapture::Collect);
            return;
        }
        if (Status != EViewStatus::Complete) return Fail();
        Emit(TEXT("host"), Report.Pair.Host, Report.Host);
        Emit(TEXT("peer"), Report.Pair.Peer, Report.Peer);
        UE_LOG(LogTemp, Display, TEXT("GENESIS_VIEW_AUDIT complete raw=%u trimmed=%u"),
               Report.RawFrames, Report.Pair.Host.Samples);
        Done = true;
        Retire();
    }

    void OnEnd()
    {
        check(IsInGameThread());
        if (!SameCapture() || !Span.Finish(GFrameCounter, Profiler->GetCaptureFrameNumber())) return Fail();
        Collect();
    }

public:
    void Register()
    {
        check(IsInGameThread());
        const TCHAR* Args = FCommandLine::Get();
        if (Profiler || IsRunningCommandlet() || !FApp::IsUnattended() ||
            FParse::Param(Args, TEXT("game")) || FParse::Param(Args, TEXT("RenderOffscreen")) ||
            FParse::Param(Args, TEXT("nullrhi")) || !FParse::Param(Args, TEXT("ViewAudit")) ||
            !FParse::Param(Args, TEXT("unattended")) || !FParse::Param(Args, TEXT("CompanionTest")) ||
            !FParse::Param(Args, TEXT("PairAudit"))) return;

        Profiler = FCsvProfiler::Get();
        First = Profiler->OnCSVProfileFirstFrame().AddRaw(this, &FViewCapture::OnFirst);
        Row = Profiler->OnCSVProfileEndFrame().AddRaw(this, &FViewCapture::OnRow);
        Requested = Profiler->OnCSVProfileEndRequested().AddRaw(this, &FViewCapture::OnRequest);
        End = Profiler->OnCSVProfileEnd().AddRaw(this, &FViewCapture::OnEnd);
    }

    void Unregister()
    {
        check(IsInGameThread());
        if (!Profiler) return;
        Profiler->OnCSVProfileFirstFrame().Remove(First);
        Profiler->OnCSVProfileEndFrame().Remove(Row);
        Profiler->OnCSVProfileEndRequested().Remove(Requested);
        Profiler->OnCSVProfileEnd().Remove(End);
        if (!Done) Fail();
        Profiler = nullptr;
    }
};
}
#else
namespace Unwritten::Observatory
{
struct FViewCapture final
{
    void Register() {}
    void Unregister() {}
};
}
#endif
