#include "FieldCamera.h"

#if WITH_EDITOR
#include "FieldExposure.h"
#include "../Horizon.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "HAL/FileManager.h"
#include "../PhotoIndex.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

#if defined(FIELD_ASYNC_READBACK) && FIELD_ASYNC_READBACK
#include "FieldReadback.h"
#define FIELD_USE_READBACK 1
#else
#define FIELD_USE_READBACK 0
#endif

// Both studies use the same final SDR view, world clock and integration.
struct FFieldStudy
{
    FieldKit::TimedExposure Exposure;
    TArray<FColor> Frame;
    bool Recorded=false;
    double MaxMotion=0.;
#if FIELD_USE_READBACK
    TSharedPtr<FFieldReadback,ESPMode::ThreadSafe> Transfer;
    TArray<FColor> Reference;
    double IssueMs=0.,MaxGameMs=0.;
    bool Measure(double Before)
    {
        MaxGameMs=FMath::Max(MaxGameMs,1000.*(FPlatformTime::Seconds()-Before));
        return MaxGameMs<=100.;
    }
    bool Request(FViewport& Viewport,FIntPoint Size,double Time)
    {
        const double Before=FPlatformTime::Seconds();
        if (!Transfer->Submit(Viewport,Size,Time)) return false;
        IssueMs+=1000.*(FPlatformTime::Seconds()-Before);
        return true;
    }
#endif
    double First=0.,Previous=0.,ReadMs=0.,WorstMs=0.,Gap=0.,BlendMs=0.,WorstBlendMs=0.;
};

bool UFieldCamera::StartStudy(AHorizonController& PC)
{
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("FieldTimeStudy")) ||
        !PC.IsInputKeyDown(EKeys::RightShift)) return false;
    if (PrintFormat!=FieldKit::PrintShape::Full)
    {
        Action.Finish(PendingId);
        PendingId=0;
        Notice(TEXT("Return to full frame for a timed study"));
        return true;
    }
    if (GetNetMode()!=NM_Standalone)
    {
        Action.Finish(PendingId);
        PendingId=0;
        Notice(TEXT("Use a solo study session"));
        return true;
    }
    const bool Deferred=FParse::Param(FCommandLine::Get(),TEXT("FieldReadback"));
#if FIELD_USE_READBACK
    if (Deferred && (PreviousTransfer.IsValid() || GetWorld()->WorldType!=EWorldType::PIE ||
        !FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest"))))
#else
    if (Deferred)
#endif
    {
        Action.Finish(PendingId);
        PendingId=0;
        Notice(TEXT("Deferred study unavailable"));
        return true;
    }
    Study=MakeShared<FFieldStudy>();
#if FIELD_USE_READBACK
    if (Deferred)
    {
        Study->Transfer=MakeShared<FFieldReadback,ESPMode::ThreadSafe>();
        PreviousTransfer=Study->Transfer;
    }
#endif
    if (!Study->Exposure.Open(PendingId,OutputSize.X,OutputSize.Y,10.))
    {
        StopStudy();
        return true;
    }
    if (auto* HUD=Cast<AWaymarkHUD>(PC.GetHUD())) HUD->CaptureFrame=GFrameCounter;
    RenderHandle=UGameViewportClient::OnViewportRendered().AddUObject(this,&UFieldCamera::Rendered);
    return true;
}

void UFieldCamera::StopStudy()
{
    if (FinishingStudy)
    {
        if (StudyCancel) StudyCancel->store(true);
        FinishingStudy=false;
        Action.Finish(PendingId);
        PendingId=0;
        PendingPath.Reset();
        UE_LOG(LogTemp,Display,TEXT("FIELD_TIME cancelled during processing"));
    }
    if (!Study) return;
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    RenderHandle.Reset();
    const int Count=Study->Exposure.Samples();
#if FIELD_USE_READBACK
    if (Study->Transfer) Study->Transfer->Slot.Close();
#endif
    Study.Reset();
    if (Action.Finish(PendingId)) Notice(TEXT("Timed exposure cancelled"));
    PendingId=0;
    UE_LOG(LogTemp,Display,TEXT("FIELD_TIME cancelled samples=%d"),Count);
}

void UFieldCamera::SampleStudy(FViewport* Viewport)
{
    auto* PC=Driver.Get();
    if (!PC || !PendingId || PendingId!=Action.Ticket || !FrameReady(*PC) ||
        GIsHighResScreenshot || FScreenshotRequest::IsScreenshotRequested() ||
        Viewport->GetSceneHDREnabled() || OutputSize!=Viewport->GetRenderTargetTextureSizeXY())
    {
        StopStudy();
        return;
    }
    auto& S=*Study;
    const double Now=GetWorld()->GetTimeSeconds();
    const auto& View=PC->PlayerCameraManager->GetCameraCacheView();
    if (!S.Recorded)
    {
        RecordView(*PC);
        if (!Draft.PhotoId.IsValid()) { StopStudy(); return; }
        S.First=S.Previous=Now;
    }
#if FIELD_USE_READBACK
    if (!S.Transfer || !S.Transfer->Slot.ShutterClosed(S.First,10.))
#endif
    {
        // Do not reject motion after the last required view was submitted.
        // Use the actual view, including the opening frame, for optical checks.
        const auto& Post=View.PostProcessSettings;
        const auto& Optics=Draft.Lens;
        const bool StableLens=View.PostProcessBlendWeight==1.f &&
            Post.bOverride_DepthOfFieldSensorWidth && Post.DepthOfFieldSensorWidth==float(Optics.SensorMm) &&
            Post.bOverride_DepthOfFieldFocalDistance && Post.DepthOfFieldFocalDistance==float(Optics.FocusCm) &&
            Post.bOverride_DepthOfFieldFstop && Post.DepthOfFieldFstop==float(Optics.FStop);
        const bool Fixed=View.Location.Equals(Draft.Position,.05) && View.Rotation.Equals(Draft.Rotation,.005) &&
            FMath::IsNearlyEqual(View.FOV,Draft.HorizontalFov,.005f);
        const double ShiftCm=FVector::Dist(View.Location,Draft.Position);
        const double AngleRad=View.Rotation.Quaternion().AngularDistance(Draft.Rotation.Quaternion());
        const double Motion=FieldKit::ExposureStability::Bound(OutputSize.X,OutputSize.Y,Draft.HorizontalFov,View.FOV,
            ShiftCm,AngleRad);
        if (!Fixed || !StableLens || !(Motion<=FieldKit::ExposureStability::MaxPixels))
        {
            const double RotationBound=FieldKit::ExposureStability::Bound(OutputSize.X,OutputSize.Y,
                Draft.HorizontalFov,Draft.HorizontalFov,0.,AngleRad);
            UE_LOG(LogTemp,Display,TEXT("FIELD_TIME view changed fixed=%d lens=%d mm=%.3f boundPx=%.8f turnDeg=%.8f turnPx=%.8f shiftCm=%.8f fovDelta=%.8f"),
                int(Fixed),int(StableLens),Optics.Mm,Motion,FMath::RadiansToDegrees(AngleRad),RotationBound,
                ShiftCm,double(FMath::Abs(View.FOV-Draft.HorizontalFov)));
            StopStudy();
            return;
        }
        S.MaxMotion=FMath::Max(S.MaxMotion,Motion);
        S.Recorded=true;
    }
    double Captured=Now;
    const double Before=FPlatformTime::Seconds();
#if FIELD_USE_READBACK
    if (S.Transfer)
    {
        auto& Reader=*S.Transfer;
        using Phase=FFieldReadback::Phase;
        const auto State=Reader.Slot.Status();
        if (State==Phase::Failed || State==Phase::Closed) { StopStudy(); return; }
        if (State==Phase::Empty)
        {
            if (S.Exposure.Samples() && Now-S.Previous<.08 && Now-S.First<10.) return;
            if (!S.Request(*Viewport,OutputSize,Now) || !S.Measure(Before)) { StopStudy(); return; }
            // Only on the cancelled calibration take. Prove the actual
            // texture, frame, channels and pitch against the stock read.
            if (Reader.Sent==1 && !CheckedReadback && FParse::Param(FCommandLine::Get(),TEXT("FieldReference")) &&
                (!GetViewportScreenShot(Viewport,S.Reference) || S.Reference.Num()!=OutputSize.X*OutputSize.Y))
            {
                StopStudy();
                return;
            }
            return;
        }
        if (Now-Reader.Slot.RenderTime()>.2) { StopStudy(); return; }
        if (!Reader.Collect(S.Frame))
        {
            if (State==Phase::Waiting) Reader.CheckFence();
            if (!S.Measure(Before)) StopStudy();
            return;
        }
        Captured=Reader.Slot.RenderTime();
        if (S.Reference.Num())
        {
            int32 Different=0;
            for (int32 I=0; I<S.Reference.Num(); ++I)
            {
                const FColor& A=S.Reference[I];
                const FColor& B=S.Frame[I];
                Different+=int(A.R!=B.R || A.G!=B.G || A.B!=B.B);
            }
            UE_LOG(LogTemp,Display,TEXT("FIELD_REFERENCE pixels=%d different=%d"),S.Reference.Num(),Different);
            S.Reference.Empty();
            if (Different) { StopStudy(); return; }
            CheckedReadback=true;
        }
    }
    else
#endif
    {
        if (S.Exposure.Samples() && Now-S.Previous<.08 && Now-S.First<10.) return;
        if (!GetViewportScreenShot(Viewport,S.Frame) || S.Frame.Num()!=OutputSize.X*OutputSize.Y)
        {
            StopStudy();
            return;
        }
    }
    const double Read=1000.*(FPlatformTime::Seconds()-Before);
    S.ReadMs+=Read;
    S.WorstMs=FMath::Max(Read,S.WorstMs);
    S.Gap=FMath::Max(Captured-S.Previous,S.Gap);
    S.Previous=Captured;
    auto* Bytes=reinterpret_cast<uint8*>(S.Frame.GetData());
    const int64 Count=int64(S.Frame.Num())*4;
    const double Blending=FPlatformTime::Seconds();
    const auto Status=S.Exposure.Sample(PendingId,Captured,OutputSize.X,OutputSize.Y,Bytes,Count);
    const double Cost=1000.*(FPlatformTime::Seconds()-Blending);
    S.BlendMs+=Cost;
    S.WorstBlendMs=FMath::Max(Cost,S.WorstBlendMs);
    using Result=FieldKit::TimedExposure::Result;
    if (Status==Result::Rejected || Read+Cost>100.) { StopStudy(); return; }
#if FIELD_USE_READBACK
    if (S.Transfer)
    {
        auto& Reader=*S.Transfer;
        if (Status!=Result::Complete)
        {
            // Hand the same allocation back to the one staging slot.
            Swap(S.Frame,Reader.Pixels);
            if (((Now-Captured>=.08 || Now-S.First>=10.) && !S.Request(*Viewport,OutputSize,Now)) ||
                !S.Measure(Before)) StopStudy();
            return;
        }
        if (!S.Measure(Before)) { StopStudy(); return; }
        UE_LOG(LogTemp,Display,TEXT("FIELD_TRANSFER sent=%d received=%d checks=%d staged=%llu issueMs=%.3f mapMaxMs=%.3f sampleMaxMs=%.3f deliveryMaxMs=%.3f"),
            Reader.Sent,Reader.Received,Reader.Checks,Reader.StagingBytes,S.IssueMs,Reader.MaxMapMs,S.MaxGameMs,Reader.MaxLatencyMs);
        Reader.Slot.Close();
    }
#endif
    if (Status!=Result::Complete) return;

    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
    const auto Name=[&](int32 N){ return Folder / FString::Printf(TEXT("ScreenShot%05d.png"),N); };
    auto& Files=IFileManager::Get();
    const int32 Index=Unwritten::Photo::Next(0,[&](int32 N){ return Files.FileExists(*Name(N)); });
    if (Index<0) { StopStudy(); return; }
    const FString Path=Name(Index);
    const int Samples=S.Exposure.Samples();
    const int64 Storage=S.Exposure.Storage();
    // Transfer only plain measurements and the accumulator. No queued
    // command, staging resource or camera may survive in this callback.
    UE_LOG(LogTemp,Display,TEXT("FIELD_STEADY maxBoundPx=%.8f"),S.MaxMotion);
    DevelopStudy=[Film=MoveTemp(S.Exposure),Ticket=PendingId,Folder,Path,Samples,Storage,
        Span=Captured-S.First,Gap=S.Gap,ReadMs=S.ReadMs,WorstMs=S.WorstMs,
        BlendMs=S.BlendMs,WorstBlendMs=S.WorstBlendMs](TArray<FColor>& Image,const std::atomic<bool>& Abort) mutable
    {
        const double Finalize=FPlatformTime::Seconds();
        uint64 Total=0,Free=0;
        if (Abort.load() || !FPlatformMisc::GetDiskTotalAndFreeSpace(Folder,Total,Free) || Free<(30ull<<30)+(128ull<<20) ||
            IFileManager::Get().FileExists(*Path) ||
            !Film.Finish(Ticket,reinterpret_cast<uint8*>(Image.GetData()),int64(Image.Num())*4,&Abort)) return false;
        UE_LOG(LogTemp,Display,TEXT("FIELD_TIME blendMeanMs=%.2f blendMaxMs=%.2f finalizeMs=%.2f"),
            BlendMs/Samples,WorstBlendMs,1000.*(FPlatformTime::Seconds()-Finalize));
        UE_LOG(LogTemp,Display,TEXT("FIELD_TIME duration=10 samples=%d world=%.4f gap=%.4f readMeanMs=%.2f readMaxMs=%.2f buffer=%lld released=%lld file=%s"),
            Samples,Span,Gap,ReadMs/Samples,WorstMs,Storage,Film.Storage(),*FPaths::GetCleanFilename(Path));
        return true;
    };
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    RenderHandle.Reset();
    PendingPath=Path;
    Draft.Filename=FPaths::GetCleanFilename(Path);
    Draft.IntegratedSeconds=10.;
    Draft.IntegratedSamples=Samples;
    TArray<FColor> Output=MoveTemp(S.Frame);
    Study.Reset();
    Started=FPlatformTime::Seconds();
    StudyCancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    FinishingStudy=true;
    VerifyPrint(MoveTemp(Output));
}
#undef FIELD_USE_READBACK
#endif
