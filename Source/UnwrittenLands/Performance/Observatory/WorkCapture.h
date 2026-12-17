#pragma once
#include "CoreMinimal.h"
#include "ProfilingDebugging/CsvProfiler.h"

#if PLATFORM_WINDOWS && WITH_EDITOR && UE_BUILD_DEVELOPMENT && CSV_PROFILER && !CSV_PROFILER_MINIMAL && !CSV_PROFILER_USE_CUSTOM_FRAME_TIMINGS
#include "Windows/WindowsHWrapper.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ViewInterval.h"
#include "WorkSample.h"

namespace Unwritten::Observatory
{
// Opt-in, one unattended settled Host pair. Read the calling game thread only.
// OnCSVProfileEndFrame occurs at a different boundary from CSV FrameTime.
class FWorkCapture final
{
    FViewInterval Span;
    FWorkClock Clock;
    FClothWindow Cloth;
    FDelegateHandle First, Row, Requested, End;
    FCsvProfiler* Profiler=nullptr;
    FGuid CaptureId;
    int32 Raw=0;
    int64 SumUser=0, SumKernel=0, SumWall=0, Moves=0, Steps=0, NoStep=0, Displays=0;
    bool Done=false;

    static uint64 Ticks(const FILETIME& Stamp)
    {
        return (uint64(Stamp.dwHighDateTime)<<32) | uint64(Stamp.dwLowDateTime);
    }

    bool Same() const
    {
        return !Done && CaptureId.IsValid() && Profiler->GetCsvID()==CaptureId;
    }

    void Fail()
    {
        if (FClothWindow::Active==&Cloth) FClothWindow::Active=nullptr;
        if (!Done) UE_LOG(LogTemp,Display,TEXT("GENESIS_WORK incomplete"));
        Done=true;
    }

    void OnFirst()
    {
        check(IsInGameThread());
        if (Done || CaptureId.IsValid() || FClothWindow::Active)
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_WORK repeated"));
            return Fail();
        }
        CaptureId=Profiler->GetCsvID();
        if (!Same() || !Span.Begin(GFrameCounter,Profiler->GetCaptureFrameNumber())) return Fail();
        FClothWindow::Active=&Cloth;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_WORK begin clock=thread100ns trim=5"));
    }

    void OnRow()
    {
        check(IsInGameThread());
        const int32 Index=Profiler->GetCaptureFrameNumber();
        if (!Same() || !Span.EndFrame(GFrameCounter,Index)) return Fail();
        if (Raw && Index==Raw) return; // Writer catch-up is outside the requested rows.
        if (Cloth.Invalid || FClothWindow::Active!=&Cloth) return Fail();
        FILETIME Created{}, ExitTime{}, Kernel{}, User{};
        if (!::GetThreadTimes(::GetCurrentThread(),&Created,&ExitTime,&Kernel,&User)) return Fail();
        FWorkDelta D;
        if (!Clock.Record({Ticks(User),Ticks(Kernel),FPlatformTime::Seconds(),uint32(::GetCurrentThreadId())},D))
            return Fail();
        CSV_CUSTOM_STAT_GLOBAL(ULWorkOrdinal,Index+1,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkWallUs,D.WallUs,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkUser,D.User,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkKernel,D.Kernel,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkMoves,Cloth.Moves,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkSteps,Cloth.Steps,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkNoStep,Cloth.NoStep,ECsvCustomStatOp::Set);
        CSV_CUSTOM_STAT_GLOBAL(ULWorkDisplays,Cloth.Displays,ECsvCustomStatOp::Set);
        SumUser+=D.User;
        SumKernel+=D.Kernel;
        SumWall+=D.WallUs;
        Moves+=Cloth.Moves;
        Steps+=Cloth.Steps;
        NoStep+=Cloth.NoStep;
        Displays+=Cloth.Displays;
        Cloth={};
        if (Raw) FClothWindow::Active=nullptr;
    }

    void OnRequest()
    {
        check(IsInGameThread());
        const int32 Index=Profiler->GetCaptureFrameNumber();
        if (!Same() || !Span.StopRequested(GFrameCounter,Index)) return Fail();
        Raw=Index+1;
    }

    void OnEnd()
    {
        check(IsInGameThread());
        const int32 Count=Profiler->GetCaptureFrameNumber();
        if (!Same() || Raw+1!=Count || !Span.Finish(GFrameCounter,Count) ||
            FClothWindow::Active) return Fail();
        UE_LOG(LogTemp,Display,TEXT("GENESIS_WORK complete raw=%d wall=%lld user=%lld kernel=%lld moves=%lld steps=%lld zero=%lld displays=%lld"),
               Raw,SumWall,SumUser,SumKernel,Moves,Steps,NoStep,Displays);
        Done=true;
    }

public:
    void Register()
    {
        check(IsInGameThread());
        const TCHAR* Args=FCommandLine::Get();
        if (Profiler || IsRunningCommandlet() || !FApp::IsUnattended()) return;
        for (const TCHAR* Key:{TEXT("WorkAudit"),TEXT("SettlePair"),TEXT("CompanionTest"),
                              TEXT("PairAudit"),TEXT("unattended")})
            if (!FParse::Param(Args,Key)) return;
        for (const TCHAR* Key:{TEXT("game"),TEXT("nullrhi"),TEXT("RenderOffscreen"),TEXT("ViewAudit"),
                              TEXT("ClassicWalker"),TEXT("PairTrace")})
            if (FParse::Param(Args,Key)) return;
        Profiler=FCsvProfiler::Get();
        First=Profiler->OnCSVProfileFirstFrame().AddRaw(this,&FWorkCapture::OnFirst);
        Row=Profiler->OnCSVProfileEndFrame().AddRaw(this,&FWorkCapture::OnRow);
        Requested=Profiler->OnCSVProfileEndRequested().AddRaw(this,&FWorkCapture::OnRequest);
        End=Profiler->OnCSVProfileEnd().AddRaw(this,&FWorkCapture::OnEnd);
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
        Profiler=nullptr;
    }
};
}
#else
namespace Unwritten::Observatory
{
struct FWorkCapture final
{
    void Register() {}
    void Unregister() {}
};
}
#endif
