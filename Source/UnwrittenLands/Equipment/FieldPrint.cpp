#include "FieldCamera.h"
#include "../Horizon.h"
#include "Async/Async.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace FieldPrint
{
static bool Verify(const FString& Path,FIntPoint Size,double& ReadAt)
{
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
    if (!Reader || Reader->TotalSize()<45 || Reader->TotalSize()>32*1024*1024) return false;
    TArray<uint8> Data;
    Data.SetNumUninitialized(int32(Reader->TotalSize()));
    Reader->Serialize(Data.GetData(),Data.Num());
    ReadAt=FPlatformTime::Seconds();
    if (Reader->IsError()) return false;
    const uint8 Header[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82};
    const uint8 End[]={0,0,0,0,73,69,78,68,174,66,96,130};
    if (FMemory::Memcmp(Data.GetData(),Header,sizeof Header) ||
        FMemory::Memcmp(Data.GetData()+Data.Num()-sizeof End,End,sizeof End) ||
        Data[24]!=8 || (Data[25]!=2 && Data[25]!=6)) return false;
    auto Word=[&](int I){return (uint32(Data[I])<<24)|(uint32(Data[I+1])<<16)|(uint32(Data[I+2])<<8)|Data[I+3];};
    if (Word(16)!=uint32(Size.X) || Word(20)!=uint32(Size.Y)) return false;
    FImage Image;
    return FImageUtils::DecompressImage(Data.GetData(),Data.Num(),Image) && Image.SizeX==Size.X && Image.SizeY==Size.Y;
}
}

void UFieldCamera::ClearCaptureProbe()
{
    if (!ProcessedHandle.IsValid()) return;
    FScreenshotRequest::OnScreenshotRequestProcessed().Remove(ProcessedHandle);
    ProcessedHandle.Reset();
}

void UFieldCamera::CaptureProcessed()
{
    // Never attribute another viewport's later frame to this request.
    if (ShutterFrame==GFrameCounter && PendingId) ProcessedAt=FPlatformTime::Seconds();
    ClearCaptureProbe();
}

void UFieldCamera::Shutter(AHorizonController& PC)
{
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!Viewport || !Viewport->Viewport || PC.GetGameInstance()->GetLocalPlayers().Num()!=1 ||
        !Lens.Valid() || PendingId || Verifying || FScreenshotRequest::IsScreenshotRequested() ||
        GIsHighResScreenshot || FPlatformTime::Seconds()-LastRequest<.45)
    {
        Notice(TEXT("Shutter busy"));
        return;
    }
    const auto Size=Viewport->Viewport->GetRenderTargetTextureSizeXY();
    uint64 Total=0,Free=0;
    if (Size.X<=0 || Size.Y<=0 || Size.X>8192 || Size.Y>8192 || int64(Size.X)*Size.Y>9*1024*1024 ||
        Viewport->Viewport->GetSceneHDREnabled())
    {
        Notice(TEXT("Use a standard SDR viewport"));
        return;
    }
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
    if (!IFileManager::Get().MakeDirectory(*Folder,true) ||
        !FPlatformMisc::GetDiskTotalAndFreeSpace(Folder,Total,Free) || Free<(30ull<<30)+(128ull<<20))
    {
        Notice(TEXT("Storage unavailable"));
        return;
    }
    PendingId=Action.Start(FieldKit::Phase::Capturing);
    if (!PendingId) return;
    Started=LastRequest=FPlatformTime::Seconds();
    OutputSize=Size;
    RefreshIntent(false);
    ShutterFrame=GFrameCounter;
    if (auto* HUD=Cast<AWaymarkHUD>(PC.GetHUD())) HUD->CaptureFrame=ShutterFrame;
    RenderHandle=UGameViewportClient::OnViewportRendered().AddUObject(this,&UFieldCamera::Rendered);
}

// UE 5.9 processes the global request immediately after this broadcast.
// Issue it only on the owning viewport, after suppressing that HUD frame.
void UFieldCamera::Rendered(FViewport* Viewport)
{
    auto* Client=GetWorld()->GetGameViewport();
    if (!Client || Client->Viewport!=Viewport) return;
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    RenderHandle.Reset();
    auto* PC=Driver.Get();
    if (!PC || !PendingId || PendingId!=Action.Ticket || ShutterFrame!=GFrameCounter ||
        FScreenshotRequest::IsScreenshotRequested() || GIsHighResScreenshot ||
        OutputSize!=Viewport->GetRenderTargetTextureSizeXY()) return;
    if (!FrameReady(*PC)) return;
    RecordView(*PC);
    if (!Draft.PhotoId.IsValid()) return;
    PC->RequestPhotograph(true);
    if (!FScreenshotRequest::IsScreenshotRequested())
    {
        Action.Finish(PendingId);
        PendingId=0;
        Notice(TEXT("Shutter unavailable"));
        return;
    }
    PendingPath=FScreenshotRequest::GetFilename();
    RequestedAt=ProcessedAt=0.;
    static const bool TracePrint=FParse::Param(FCommandLine::Get(),TEXT("FieldLatency"));
    if (TracePrint)
    {
        RequestedAt=FPlatformTime::Seconds();
        ProcessedHandle=FScreenshotRequest::OnScreenshotRequestProcessed().AddUObject(this,&UFieldCamera::CaptureProcessed);
    }
    Draft.Filename=FPaths::GetCleanFilename(PendingPath);
    // Feedback acknowledges the shutter. Only the decoder can confirm a save.
    if (Click && !bSilentShutter && FMath::IsFinite(Definition->ShutterGain) && Definition->ShutterGain>0.f)
        UGameplayStatics::PlaySound2D(this,Click,FMath::Min(Definition->ShutterGain,1.f),1.f,0.f,nullptr,PC,false);
    Notice(TEXT("Checking photograph"));
}

void UFieldCamera::CheckPrint()
{
    if (!PendingId) return;
    if (ShutterFrame!=GFrameCounter) ClearCaptureProbe();
    if (FPlatformTime::Seconds()-Started>5. || (PendingPath.IsEmpty() && ShutterFrame!=GFrameCounter))
    {
        UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
        RenderHandle.Reset();
        if (Action.Finish(PendingId)) Notice(TEXT("Photograph unverified"));
        PendingId=0;
        PendingPath.Reset();
        return;
    }
    if (PendingPath.IsEmpty() || Verifying || FScreenshotRequest::IsScreenshotRequested()) return;
    Verifying=true;
    const uint32 Ticket=PendingId;
    const TWeakObjectPtr<UFieldCamera> Self(this);
    const double Queued=FPlatformTime::Seconds();
    Async(EAsyncExecution::ThreadPool,[Self,Ticket,Queued,Path=PendingPath,Size=OutputSize]{
        const double Worker=FPlatformTime::Seconds();
        double ReadAt=0.;
        const bool Ok=FieldPrint::Verify(Path,Size,ReadAt);
        const double Checked=FPlatformTime::Seconds();
        AsyncTask(ENamedThreads::GameThread,[Self,Ticket,Ok,Queued,Worker,ReadAt,Checked]{
            const double Delivered=FPlatformTime::Seconds();
            auto* Kit=Self.Get();
            if (!Kit) return;
            Kit->Verifying=false;
            if (Kit->PendingId!=Ticket) return;
            Kit->PendingId=0;
            Kit->PendingPath.Reset();
            const bool StillViewing=Kit->Action.Finish(Ticket);
            if (!Kit->Driver.IsValid() || Kit->Driver->GetPawn()!=Kit->GetOwner()) return;
            if (Ok)
            {
                ++Kit->VerifiedPrints;
                if (Kit->Draft.PhotoId.IsValid()) Kit->OnFieldPrint.Broadcast(Kit->Draft);
            }
            if (StillViewing) Kit->Notice(Ok ? TEXT("Photograph saved") : TEXT("Photograph unverified"));
            const double Completed=FPlatformTime::Seconds();
            if (Kit->RequestedAt>0.)
            {
                const auto Ms=[Kit](double At){return At>0. ? (At-Kit->Started)*1000. : -1.;};
                UE_LOG(LogTemp,Display,TEXT("FIELD_LATENCY ticket=%u mode=%d frames=%llu viewing=%d request=%.3f processed=%.3f queued=%.3f worker=%.3f read=%.3f checked=%.3f delivered=%.3f done=%.3f"),
                    Ticket,int(Kit->GetNetMode()),GFrameCounter-Kit->ShutterFrame,int(StillViewing),
                    Ms(Kit->RequestedAt),Ms(Kit->ProcessedAt),Ms(Queued),Ms(Worker),Ms(ReadAt),
                    Ms(Checked),Ms(Delivered),Ms(Completed));
            }
            UE_LOG(LogTemp,Display,TEXT("FIELD_PRINT ok=%d size=%dx%d throughVerificationMs=%.1f"),
                int(Ok),Kit->OutputSize.X,Kit->OutputSize.Y,(Completed-Kit->Started)*1000.);
        });
    });
}

void UFieldCamera::RefreshIntent(bool Closing)
{
    auto* PC=Driver.Get();
    if (!OnFieldViewIntent.IsBound() || !PC || !PC->PlayerCameraManager) return;
    const auto& POV=PC->PlayerCameraManager->GetCameraCacheView();
    FFieldViewIntent IntentView;
    IntentView.Generation=ViewGeneration;
    IntentView.Released=Closing;
    IntentView.Raising=Action.Eye<1.;
    IntentView.Capturing=Action.State==FieldKit::Phase::Capturing;
    IntentView.DesiredHorizontal=Lens.Degrees();
    IntentView.CurrentHorizontal=POV.FOV;
    IntentView.Position=POV.Location;
    IntentView.Rotation=POV.Rotation;
    if (auto* Client=GetWorld()->GetGameViewport(); Client && Client->Viewport)
        IntentView.Output=Client->Viewport->GetRenderTargetTextureSizeXY();
    IntentView.ExpiresAt=FPlatformTime::Seconds()+(Closing ? 0. : .35);
    OnFieldViewIntent.Broadcast(IntentView);
}

void UFieldCamera::RecordView(AHorizonController& PC)
{
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    Draft={};
    if (!Lens.Valid() || !FMath::IsNearlyEqual(float(Lens.Degrees()),View.FOV,.05f) ||
        View.Location.ContainsNaN() || View.Rotation.ContainsNaN()) return;
    Draft.PhotoId=FGuid::NewGuid();
    Draft.Utc=FDateTime::UtcNow();
    Draft.Position=View.Location;
    Draft.Rotation=View.Rotation;
    Draft.Lens=Lens;
    Draft.HorizontalFov=View.FOV;
    Draft.Pixels=OutputSize;
    TActorIterator<AIsland> Island(GetWorld());
    if (Island && Island->Ready)
    {
        Draft.World=Island->WorldId;
        const auto Weather=Island->SampleEnvironment(View.Location);
        if (Weather.bValid && FMath::IsFinite(Weather.ServerSeconds) &&
            FMath::IsFinite(Weather.Rain) && !Weather.Wind.ContainsNaN())
        {
            Draft.ServerSeconds=Weather.ServerSeconds;
            Draft.Rain=Weather.Rain;
            Draft.Wind=Weather.Wind;
        }
    }
}
