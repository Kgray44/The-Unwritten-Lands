#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if !UE_BUILD_SHIPPING
#include "ObservatoryAccess.h"
#include "Radiance/Review.h"
#include "Radiance/Raster.h"
#include "RunningBuild.h"
#include "Containers/Ticker.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#endif

// A review may already be running when the owner launches Play. Only a
// leased, isolated offscreen game can volunteer to exit. Never exit an
// authoring editor, cook or an interactive play session.
class FUnwrittenReviewModule final : public FDefaultGameModuleImpl
{
    TUniquePtr<Unwritten::Observatory::FEngineSession> Capture;
    FTSTicker::FDelegateHandle PlayerCheck;
    FDelegateHandle PreExit;
    bool Review=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FDelegateHandle MotionFrame;
    void ArmSequence(const TCHAR* Args)
    {
        // Isolated offscreen review only. Keep all injected actions intact,
        // including those falling on the first frame after a discontinuity.
        int32 Start=0, Count=0, X=0, Y=0;
        if (!FParse::Param(Args,TEXT("BookRoute")) || !FParse::Param(Args,TEXT("SaveToUserDir")) ||
            !FParse::Value(Args,TEXT("MotionStart="),Start) ||
            !FParse::Value(Args,TEXT("MotionCount="),Count) ||
            !FParse::Value(Args,TEXT("ResX="),X) || !FParse::Value(Args,TEXT("ResY="),Y) ||
            X<1 || Y<1 || X>2560 || Y>1600 || Start<1 || Start>3000 || Count<1 || Count>384) return;
        // Request after input, optics and HUD have finished, immediately before
        // ProcessScreenShots. An earlier request blocks ordinary field actions.
        MotionFrame=UGameViewportClient::OnViewportRendered().AddLambda([Start,Count](FViewport* Viewport)
        {
            if (!GEngine || !GEngine->GameViewport || !Viewport || Viewport!=GEngine->GameViewport->Viewport) return;
            if (GFrameCounter<uint64(Start) || GFrameCounter>=uint64(Start+Count)) return;
            const auto Size=Viewport->GetSizeXY();
            if (Size.X>2560 || Size.Y>1600 || Size.X<=0 || Size.Y<=0) return;
            const FString File=FPaths::ScreenShotDir()/FString::Printf(TEXT("Motion%05llu.png"),GFrameCounter);
            if (FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileExists(*File))
            {
                UE_LOG(LogTemp,Error,TEXT("MOTION_CONFLICT frame=%llu"),GFrameCounter);
                return;
            }
            FScreenshotRequest::RequestScreenshot(File,true,false,false);
            UE_LOG(LogTemp,Display,TEXT("MOTION_REQUEST frame=%llu dt=%.8f"),GFrameCounter,FApp::GetDeltaTime());
        });
    }
#endif
    void ReleaseCapture()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        UGameViewportClient::OnViewportRendered().Remove(MotionFrame);
        MotionFrame.Reset();
#endif
        Radiance::Stop();
        if (!Capture) return;
        Capture->Stop();
        if (Review)
        {
            const auto Result=Capture->Read().Snapshot();
            UE_LOG(LogTemp,Display,TEXT("GENESIS_OBSERVATORY end_frame_count=%d mean_ms=%.3f"),
                   int32(Result.Count),Result.MeanMs);
        }
        Capture.Reset();
    }
public:
    Unwritten::Observatory::FEngineSession* GetCapture(bool Create)
    {
        if (Create && !Capture && !IsEngineExitRequested() && !IsRunningCommandlet())
            Capture=MakeUnique<Unwritten::Observatory::FEngineSession>();
        return Capture.Get();
    }
    void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
        UE_LOG(LogTemp,Display,TEXT("GENESIS_BUILD %s revision=%s"),
               Genesis::RunningBuild::Title, Genesis::RunningBuild::Revision);
        PreExit=FCoreDelegates::OnPreExit.AddRaw(this,&FUnwrittenReviewModule::ReleaseCapture);
        Radiance::StartRaster();
#if WITH_EDITOR
        const TCHAR* Args=FCommandLine::Get();
        if (IsRunningCommandlet() || !FParse::Param(Args,TEXT("game")) ||
            !FParse::Param(Args,TEXT("unattended")) || !FParse::Param(Args,TEXT("RenderOffscreen")) ||
            !FParse::Param(Args,TEXT("WaymarkTest"))) return;
        const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
        if (Root.IsEmpty()) return;
#if UE_BUILD_DEVELOPMENT
        Radiance::Start();
        ArmSequence(Args);
#endif
        if (FParse::Param(Args,TEXT("ObservatoryReview")))
            if (auto* Session=GetCapture(true)) Review=Session->Start(1000./60.);
        const FString Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
#elif UE_BUILD_DEVELOPMENT
        const TCHAR* Args=FCommandLine::Get();
        if (IsRunningCommandlet() || !FApp::IsUnattended() ||
            !FParse::Param(Args,TEXT("GenesisPackageSmoke")) || !FParse::Param(Args,TEXT("unattended")) ||
            !FParse::Param(Args,TEXT("RenderOffscreen")) || !FParse::Param(Args,TEXT("SaveToUserDir"))) return;
        const FString Root=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT"));
        const FString Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_SMOKE_SIGNAL"));
        FString Dir;
        if (Root.IsEmpty() || FPaths::IsRelative(Root) || !FParse::Value(Args,TEXT("UserDir="),Dir) ||
            FPaths::IsRelative(Dir) || !FPaths::IsSamePath(FPaths::GetPath(Dir),Root/TEXT("Tests")) ||
            !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Dir) ||
            !Signal.EndsWith(TEXT(".yield")) || !FPaths::IsSamePath(FPaths::GetPath(Signal),Root/TEXT("Evidence"))) return;
#endif
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        PlayerCheck=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Root,Signal](float)
        {
            TArray<FString> Markers;
            IFileManager::Get().FindFiles(Markers,*(Root / TEXT("lease-*")),true,false);
            if (Markers.IsEmpty() && (Signal.IsEmpty() || !IFileManager::Get().FileExists(*Signal))) return true;
#if WITH_EDITOR
            UE_LOG(LogTemp,Display,TEXT("GENESIS_REVIEW YIELD player launch"));
#else
            UE_LOG(LogTemp,Display,TEXT("GENESIS_SMOKE YIELD player launch"));
#endif
            FPlatformMisc::RequestExitWithStatus(false,75);
            return false;
        }),.25f);
#endif
    }
    void ShutdownModule() override
    {
        FTSTicker::RemoveTicker(PlayerCheck);
        FCoreDelegates::OnPreExit.Remove(PreExit);
        ReleaseCapture();
        FDefaultGameModuleImpl::ShutdownModule();
    }
};
Unwritten::Observatory::FEngineSession* Unwritten::Observatory::Session(bool Create)
{
    check(IsInGameThread());
    auto* Module=FModuleManager::GetModulePtr<FUnwrittenReviewModule>(TEXT("UnwrittenLands"));
    return Module ? Module->GetCapture(Create) : nullptr;
}
IMPLEMENT_PRIMARY_GAME_MODULE(FUnwrittenReviewModule, UnwrittenLands, "UnwrittenLands");
#else
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, UnwrittenLands, "UnwrittenLands");
#endif
