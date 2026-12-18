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

// Diagnostic only. This synchronous readback needs measured frame costs
// before it can be considered for the regular player's shutter.
struct FFieldStudy
{
    FieldKit::TimedExposure Exposure;
    TArray<FColor> Frame;
    double First=0.,Previous=0.,ReadMs=0.,WorstMs=0.,Gap=0.,BlendMs=0.,WorstBlendMs=0.;
};

bool UFieldCamera::StartStudy(AHorizonController& PC)
{
    if (!FApp::IsUnattended() || !FParse::Param(FCommandLine::Get(),TEXT("FieldTimeStudy")) ||
        !PC.IsInputKeyDown(EKeys::RightShift)) return false;
    if (GetNetMode()!=NM_Standalone)
    {
        Action.Finish(PendingId);
        PendingId=0;
        Notice(TEXT("Use a solo study session"));
        return true;
    }
    Study=MakeShared<FFieldStudy>();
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
    if (!S.Exposure.Samples())
    {
        RecordView(*PC);
        if (!Draft.PhotoId.IsValid()) { StopStudy(); return; }
        S.First=S.Previous=Now;
    }
    else
    {
        // Reject even sub-degree drift, including motion between samples.
        if (!View.Location.Equals(Draft.Position,.05) || !View.Rotation.Equals(Draft.Rotation,.005) ||
            !FMath::IsNearlyEqual(View.FOV,Draft.HorizontalFov,.005f))
        {
            StopStudy();
            return;
        }
        if (Now-S.Previous<.08 && Now-S.First<10.) return;
    }
    const double Before=FPlatformTime::Seconds();
    if (!GetViewportScreenShot(Viewport,S.Frame) || S.Frame.Num()!=OutputSize.X*OutputSize.Y)
    {
        StopStudy();
        return;
    }
    const double Read=1000.*(FPlatformTime::Seconds()-Before);
    S.ReadMs+=Read;
    S.WorstMs=FMath::Max(Read,S.WorstMs);
    S.Gap=FMath::Max(Now-S.Previous,S.Gap);
    S.Previous=Now;
    auto* Bytes=reinterpret_cast<uint8*>(S.Frame.GetData());
    const int64 Count=int64(S.Frame.Num())*4;
    const double Blending=FPlatformTime::Seconds();
    const auto Status=S.Exposure.Sample(PendingId,Now,OutputSize.X,OutputSize.Y,Bytes,Count);
    const double Cost=1000.*(FPlatformTime::Seconds()-Blending);
    S.BlendMs+=Cost;
    S.WorstBlendMs=FMath::Max(Cost,S.WorstBlendMs);
    using Result=FieldKit::TimedExposure::Result;
    if (Status==Result::Rejected || Read+Cost>100.) { StopStudy(); return; }
    if (Status!=Result::Complete) return;

    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
    uint64 Total=0,Free=0;
    const auto Name=[&](int32 N){ return Folder / FString::Printf(TEXT("ScreenShot%05d.png"),N); };
    auto& Files=IFileManager::Get();
    const int32 Index=Unwritten::Photo::Next(0,[&](int32 N){ return Files.FileExists(*Name(N)); });
    if (Index<0) { StopStudy(); return; }
    const FString Path=Name(Index);
    const int Samples=S.Exposure.Samples();
    const int64 Storage=S.Exposure.Storage();
    const double Finalize=FPlatformTime::Seconds();
    if (!FPlatformMisc::GetDiskTotalAndFreeSpace(Folder,Total,Free) || Free<(30ull<<30)+(128ull<<20) ||
        Files.FileExists(*Path) ||
        !S.Exposure.Finish(PendingId,Bytes,Count))
    {
        StopStudy();
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("FIELD_TIME blendMeanMs=%.2f blendMaxMs=%.2f finalizeMs=%.2f"),
        S.BlendMs/Samples,S.WorstBlendMs,1000.*(FPlatformTime::Seconds()-Finalize));
    UE_LOG(LogTemp,Display,TEXT("FIELD_TIME duration=10 samples=%d world=%.4f gap=%.4f readMeanMs=%.2f readMaxMs=%.2f buffer=%lld released=%lld file=%s"),
        Samples,Now-S.First,S.Gap,S.ReadMs/Samples,S.WorstMs,Storage,S.Exposure.Storage(),*FPaths::GetCleanFilename(Path));
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    RenderHandle.Reset();
    PendingPath=Path;
    Draft.Filename=FPaths::GetCleanFilename(Path);
    Draft.IntegratedSeconds=10.;
    Draft.IntegratedSamples=Samples;
    TArray<FColor> Output=MoveTemp(S.Frame);
    Study.Reset();
    Started=FPlatformTime::Seconds();
    FinishingStudy=true;
    VerifyPrint(MoveTemp(Output));
}
#endif
