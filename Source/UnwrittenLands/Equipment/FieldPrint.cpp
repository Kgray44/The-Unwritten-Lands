#include "FieldCamera.h"
#include "FieldAtlas.h"
#include "FieldSubject.h"
#include "../PhotoIndex.h"
#include "HAL/IConsoleManager.h"
#include "../Horizon.h"
#include "../Camera/FreeGazeCamera.h"
#include "../UI/WayfinderHUD.h"
#include "Async/Async.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

#if WITH_EDITOR
namespace FieldJournalTest { void Save(const UWorld*,const FFieldPrint&); }
#endif

namespace FieldPrint
{
struct FPreview
{
    int32 SizeX=0,SizeY=0;
    TArray64<uint8> RawData;
    FIntPoint CentreSize=FIntPoint::ZeroValue;
    FVector2D Bracket=FVector2D::ZeroVector;
    FIntPoint DetailOrigin=FIntPoint::ZeroValue;
    TArray64<uint8> Centre;
    bool DiscoverSize=false;
    FIntPoint OriginalSize=FIntPoint::ZeroValue;
    int32 Edge=640;
    bool IncludeCentre=true;
    bool ScanHighlights=true;
    TArray64<uint8> Aid;
    FieldKit::ReviewMarks Marks;
};

static bool Verify(const FString& Path,FIntPoint Size,FBlake3Hash& Hash,FieldKit::PrintHistogram& Histogram,double& ReadAt,FPreview* Preview=nullptr,
                   const FBlake3Hash* Expected=nullptr,const std::atomic<bool>* Cancel=nullptr,TArray64<uint8>* Export=nullptr)
{
    if (Cancel && Cancel->load()) return false;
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
    const uint32 Width=Word(16),Height=Word(20);
    if (!Width || !Height || Width>8192 || Height>8192 || uint64(Width)*Height>9*1024*1024) return false;
    // Only the unbound album picker discovers dimensions from the header.
    // Captures and receipt-bound reads must match their expected size.
    if (Preview && Preview->DiscoverSize && !Expected && Size==FIntPoint::ZeroValue)
        Size=FIntPoint(int32(Width),int32(Height));
    if (Width!=uint32(Size.X) || Height!=uint32(Size.Y)) return false;
    Hash=FBlake3::HashBuffer(Data.GetData(),Data.Num());
    if ((Expected && *Expected!=Hash) || (Cancel && Cancel->load())) return false;
    FImage Image;
    if (!FImageUtils::DecompressImage(Data.GetData(),Data.Num(),Image) ||
        Image.SizeX!=Size.X || Image.SizeY!=Size.Y) return false;
    Data.Empty();
    Reader.Reset();
    if (Cancel && Cancel->load()) return false;
    if (Export)
    {
        if (!Expected || !FImageUtils::CompressImage(*Export,TEXT("png"),Image) ||
            Export->IsEmpty() || Export->Num()>32*1024*1024) return false;
        FImage Check;
        return FImageUtils::DecompressImage(Export->GetData(),Export->Num(),Check) &&
            Check.SizeX==Size.X && Check.SizeY==Size.Y && Check.Format==Image.Format &&
            Check.RawData==Image.RawData;
    }
    if (!Preview && Image.Format==ERawImageFormat::BGRA8 && Image.RawData.Num()==int64(Size.X)*Size.Y*4)
    {
        Histogram.ReadBGRA(Image.RawData.GetData(),Image.RawData.Num());
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldFormatProof")) && FApp::IsUnattended())
            UE_LOG(LogTemp,Display,TEXT("FIELD_GATE decoded=%s"),
                *LexToString(FBlake3::HashBuffer(Image.RawData.GetData(),Image.RawData.Num())));
#endif
    }
    if (Preview)
    {
        const double Scale=FMath::Min(1.,double(Preview->Edge)/FMath::Max(Size.X,Size.Y));
        const int32 W=FMath::Max(1,FMath::RoundToInt(Scale*Size.X));
        const int32 H=FMath::Max(1,FMath::RoundToInt(Scale*Size.Y));
        if (Image.Format!=ERawImageFormat::BGRA8 || Image.RawData.Num()!=int64(Size.X)*Size.Y*4) return false;
        Preview->OriginalSize=Size;
        Preview->SizeX=W;
        Preview->SizeY=H;
        Preview->RawData.SetNumUninitialized(int64(W)*H*4);
        const TArrayView<const FColor> Source(reinterpret_cast<const FColor*>(Image.RawData.GetData()),Size.X*Size.Y);
        const TArrayView<FColor> Dest(reinterpret_cast<FColor*>(Preview->RawData.GetData()),W*H);
        FImageUtils::ImageResize(Size.X,Size.Y,Source,W,H,Dest,true);
        if (Preview->RawData.Num()!=int64(W)*H*4 || (Cancel && Cancel->load())) return false;
        // Keep at most 576 KiB of original pixels. This is review only.
        // No new readback, full-size texture, second decode or file.
        if (Preview->IncludeCentre)
        {
            const int32 CW=FMath::Min(Size.X,512),CH=FMath::Min(Size.Y,288);
            const int32 Left=FieldKit::SubjectRay::DetailStart(Size.X,CW,Size.X,Preview->Bracket.X);
            const int32 Top=FieldKit::SubjectRay::DetailStart(Size.Y,CH,Size.X,Preview->Bracket.Y);
            Preview->DetailOrigin=FIntPoint(Left,Top);
            Preview->CentreSize=FIntPoint(CW,CH);
            Preview->Centre.SetNumUninitialized(int64(CW)*CH*4);
            for (int32 Y=0; Y<CH; ++Y)
                FMemory::Memcpy(Preview->Centre.GetData()+Y*CW*4,
                    Image.RawData.GetData()+((Top+Y)*Size.X+Left)*4,CW*4);
            // Keep the plain preview pristine. Build marks from the same
            // decoded pixels. Album and wall previews never take this path.
            if (Cancel && Cancel->load()) return false;
            Preview->Aid=Preview->RawData;
            if (!Preview->Marks.Apply(Image.RawData.GetData(),Size.X,Size.Y,
                Preview->Aid.GetData(),W,H,Cancel,Preview->ScanHighlights)) return false;
        }
    }
    return true;
}
}

TOptional<FieldAtlas::FPin> FieldAtlas::SurveyedPin(const FFieldPrint& Print,const FString& Leaf,
    const FBlake3Hash& Hash,const FGuid& World,const FVector& IslandOriginCm,
    TFunctionRef<bool(const FVector&)> ExploredMetres)
{
    if (IslandOriginCm.ContainsNaN() || IslandOriginCm.GetAbsMax()>1.e10) return {};
    return Pin(Print,Leaf,Hash,World,[&](const FVector& LensCm)
    {
        return ExploredMetres((LensCm-IslandOriginCm)*.01);
    });
}

TOptional<FieldAtlas::FPin> FieldAtlas::Pin(const FFieldPrint& Print,const FString& Leaf,const FBlake3Hash& Hash,
    const FGuid& World,TFunctionRef<bool(const FVector&)> Explored)
{
    if (!World.IsValid() || Print.World!=World || Print.JournalCaption(Leaf,Hash).IsEmpty() ||
        Print.Position.GetAbsMax()>1.e10 || !Explored(Print.Position)) return {};
    return FPin{Print.PhotoId,Print.Position,float(FRotator::ClampAxis(Print.Rotation.Yaw)),Print.Utc};
}

namespace FieldPrint
{
static bool NumericLeaf(const FString& Leaf)
{
    if (Leaf.Len()<15 || Leaf.Len()>26 || !Leaf.StartsWith(TEXT("ScreenShot")) ||
        !Leaf.EndsWith(TEXT(".png"))) return false;
    for (int32 I=10; I<Leaf.Len()-4; ++I)
        if (Leaf[I]<'0' || Leaf[I]>'9') return false;
    return true;
}

static TOptional<FieldAtlas::FPreview> PreviewLeaf(const FString& Leaf,FIntPoint Size,
    const FBlake3Hash* Expected,const std::atomic<bool>* Cancel)
{
    if (IsInGameThread() || (Cancel && Cancel->load()) || !NumericLeaf(Leaf) ||
        FPaths::GetCleanFilename(Leaf)!=Leaf) return {};
    FPreview Small;
    Small.DiscoverSize=!Expected;
    Small.Edge=FieldAtlas::MaxEdge;
    Small.IncludeCentre=false;
    FBlake3Hash Checked{};
    FieldKit::PrintHistogram Unused;
    double ReadAt=0.;
    const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/Leaf);
    if (IFileManager::Get().IsSymlink(*Path) ||
        !Verify(Path,Size,Checked,Unused,ReadAt,&Small,Expected,Cancel) ||
        (Cancel && Cancel->load())) return {};
    for (int64 I=3; I<Small.RawData.Num(); I+=4) Small.RawData[I]=255;
    return FieldAtlas::FPreview{{FIntPoint(Small.SizeX,Small.SizeY),MoveTemp(Small.RawData)},Small.OriginalSize,Checked};
}
}

TOptional<FieldAtlas::FPreview> FieldAtlas::LoadPreview(const FString& Leaf,const std::atomic<bool>* Cancel)
{
    return FieldPrint::PreviewLeaf(Leaf,FIntPoint::ZeroValue,nullptr,Cancel);
}

TOptional<FieldAtlas::FFrame> FieldAtlas::LoadFrame(const FFieldPrint& Print,const FString& Leaf,
    const FBlake3Hash& Hash,const std::atomic<bool>* Cancel)
{
    if (IsInGameThread() || Print.JournalCaption(Leaf,Hash).IsEmpty()) return {};
    auto Preview=FieldPrint::PreviewLeaf(Leaf,Print.Pixels,&Hash,Cancel);
    if (!Preview) return {};
    return MoveTemp(Preview->Frame);
}

TArray64<uint8> FFieldPrint::ImageOnlyCopy(const FString& Album) const
{
    if (IsInGameThread() || Album.IsEmpty() || JournalCaption(Filename,ImageHash).IsEmpty()) return {};
    TArray64<uint8> Copy;
    double ReadAt=0.;
    FBlake3Hash Hash{};
    FieldKit::PrintHistogram Stats;
    if (!FieldPrint::Verify(Album/Filename,Pixels,Hash,Stats,ReadAt,nullptr,&ImageHash,nullptr,&Copy)) return {};
    return Copy;
}

FString FFieldPrint::LightLabel(const FieldKit::ExposureDials& Dials,double Bias)
{
    const FString Time=Dials.Hz==1 ? FString(TEXT("1s")) : FString::Printf(TEXT("1/%ds"),Dials.Hz);
    return FString::Printf(TEXT("%s  ISO %d  %+.1f EV"),*Time,Dials.ISO,Bias);
}

// Keep finder, review and optional journal caption consistent for close-ups.
// Display settings only, without claiming this precision for the scene.
FString FFieldPrint::DistanceLabel(const FieldKit::Optics& LensSetting,double Cm)
{
    const double NearSpan=LensSetting.FocusCm-LensSetting.FocusRange().NearCm;
    if (NearSpan<.2) return FString::Printf(TEXT("%.3f cm"),Cm);
    const int Digits=Cm>=10000. ? 0 : (NearSpan<2. || Cm<100.) ? 3 : 2;
    return FString::Printf(TEXT("%.*f m"),Digits,Cm*.01);
}

// Suggested text only. Wayfinder owns editing and the decision to persist it.
// Leave at least 60 of its 180 characters for the player's own memory.
FString FFieldPrint::JournalCaption(const FString& Selected,const FBlake3Hash& SelectedHash) const
{
    const bool Framed=Shape!=FieldKit::PrintShape::Full;
    const FIntPoint Source=Framed ? SourcePixels : Pixels;
    const auto Gate=FieldKit::PrintGate::Fit(Shape,Source.X,Source.Y);
    if (!Gate.Valid() || Pixels!=FIntPoint(Gate.Width,Gate.Height) ||
        (Framed && (IntegratedSamples || IntegratedSeconds!=0.)) ||
        !PhotoId.IsValid() || ImageHash.IsZero() || ImageHash!=SelectedHash ||
        !Filename.Equals(Selected,ESearchCase::CaseSensitive) || !FieldPrint::NumericLeaf(Filename) ||
        !Lens.Valid() || !FMath::IsNearlyEqual(float(Gate.Horizontal(Lens.Degrees(),Source.X)),HorizontalFov,.05f) ||
        Pixels.X<=0 || Pixels.Y<=0 || Pixels.X>8192 || Pixels.Y>8192 || int64(Pixels.X)*Pixels.Y>9*1024*1024 ||
        Position.ContainsNaN() || Rotation.ContainsNaN() || Utc.GetTicks()<=0) return {};
    if (ManualLight.IsSet() && (!ManualLight->Valid() ||
        IntegratedSeconds!=0. || IntegratedSamples!=0)) return {};
    const FString Exposure=ManualLight.IsSet() ? LightLabel(*ManualLight,Lens.Bias) : FString::Printf(TEXT("%+.1f EV"),Lens.Bias);
    const FString White=Lens.Kelvin ? FString::Printf(TEXT("   %d K"),Lens.Kelvin) : FString();
    const FString Timed=IntegratedSamples>1 && IntegratedSeconds>0. ? FString::Printf(TEXT("   %.1f s blend"),IntegratedSeconds) : FString();
    if (ManualLight.IsSet())
    {
        const FString Manual=FString::Printf(TEXT("%s · %.0f° · bearing %03d° · %.0f mm f/%.1f  %s  %s%s"),
            *Filename,HorizontalFov,int32(FMath::RoundToInt(FRotator::ClampAxis(Rotation.Yaw))%360),
            Lens.Mm,Lens.FStop,*DistanceLabel(Lens,Lens.FocusCm),*Exposure,*White);
        return Manual.Len()<=120 ? Manual : FString();
    }
    const FString Caption=FString::Printf(TEXT("%s   ·   %.0f°   ·   bearing %03d°   ·   %.0f mm   f/%.1f   %s   %s%s%s"),
        *Filename,HorizontalFov,int32(FMath::RoundToInt(FRotator::ClampAxis(Rotation.Yaw))%360),
        Lens.Mm,Lens.FStop,*DistanceLabel(Lens,Lens.FocusCm),*Exposure,*White,*Timed);
    if (Sighting.IsSet() && Sighting->Valid() && World.IsValid())
    {
        const FString Named=Sighting->Species()+TEXT("   ")+Caption;
        if (Named.Len()<=120) return Named;
    }
    return Caption.Len()<=120 ? Caption : FString();
}

FString UFieldCamera::CaptionForPreview(const FString& Selected,TConstArrayView<uint8> Png) const
{
    if (Png.Num()<45 || Png.Num()>32*1024*1024) return {};
    const auto Hash=FBlake3::HashBuffer(Png.GetData(),Png.Num());
    const auto Print=MatchPrint(Selected,Hash);
    return Print ? Print->JournalCaption(Selected,Hash) : FString();
}

void UFieldCamera::ClearCaptureProbe()
{
    if (PixelHandle.IsValid())
    {
        UGameViewportClient::OnScreenshotCaptured().Remove(PixelHandle);
        PixelHandle.Reset();
        // No pixel callback. The delegated request cannot prove the origin
        // of anything that appears at this filename, even if it decodes.
        PendingPath.Reset();
    }
    if (!ProcessedHandle.IsValid()) return;
    FScreenshotRequest::OnScreenshotRequestProcessed().Remove(ProcessedHandle);
    ProcessedHandle.Reset();
}

void UFieldCamera::CapturePixels(int32 Width,int32 Height,const TArray<FColor>& Colors)
{
    // Only our already-rendered SDR frame. Never leave a listener installed
    // across frames or capture somebody else's quick shot.
    UGameViewportClient::OnScreenshotCaptured().Remove(PixelHandle);
    PixelHandle.Reset();
    if (!PendingId || PendingId!=Action.Ticket || Verifying || ShutterFrame!=GFrameCounter ||
        PendingPath!=FScreenshotRequest::GetFilename() || OutputSize!=FIntPoint(Width,Height) ||
        Colors.Num()!=int64(Width)*Height)
    {
        PendingPath.Reset();
        return;
    }
    VerifyPrint(TArray<FColor>(Colors),true);
}

void UFieldCamera::CaptureProcessed()
{
    // Never attribute another viewport's later frame to this request.
    ClearCaptureProbe();
    if (ShutterFrame!=GFrameCounter || !PendingId) return;
    if (RequestedAt>0.) ProcessedAt=FPlatformTime::Seconds();
    // UE broadcasts after writing and resetting the ordinary request.
    // Overlap decoding with the next frame. CheckPrint remains the fallback.
    if (!Verifying && PendingId==Action.Ticket && !PendingPath.IsEmpty() &&
        !FScreenshotRequest::IsScreenshotRequested())
        VerifyPrint({});
}

void UFieldCamera::Shutter(AHorizonController& PC)
{
    auto* Viewport=GetWorld()->GetGameViewport();
    if (!Viewport || !Viewport->Viewport || PC.GetGameInstance()->GetLocalPlayers().Num()!=1 ||
        !Lens.Valid() || PendingId || Verifying || FScreenshotRequest::IsScreenshotRequested() ||
        GIsHighResScreenshot || FPlatformTime::Seconds()-LastRequest<.45)
    {
        Notice(TEXT("Shutter busy"),true);
        return;
    }
    const auto Size=Viewport->Viewport->GetRenderTargetTextureSizeXY();
    uint64 Total=0,Free=0;
    if (Size.X<=0 || Size.Y<=0 || Size.X>8192 || Size.Y>8192 || int64(Size.X)*Size.Y>9*1024*1024 ||
        Viewport->Viewport->GetSceneHDREnabled())
    {
        Notice(TEXT("Use a standard SDR viewport"),true);
        return;
    }
    const FString Folder=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir());
    const bool Accessible=IFileManager::Get().MakeDirectory(*Folder,true) &&
        FPlatformMisc::GetDiskTotalAndFreeSpace(Folder,Total,Free);
#if WITH_EDITOR
    // Unattended test can only reduce the measured space.
    if (SimulatedFullDisk) Free=0;
#endif
    if (!Accessible || Free<(30ull<<30)+(128ull<<20))
    {
        Notice(TEXT("Storage unavailable"),true);
        return;
    }
    PendingId=Action.Start(FieldKit::Phase::Capturing);
    if (!PendingId) return;
    Started=LastRequest=FPlatformTime::Seconds();
    RequestedAt=ProcessedAt=0.;
    OutputSize=Size;
    Detail=EFieldReadiness::Unknown;
    NextHint=0.;
#if WITH_EDITOR
    if (StartStudy(PC)) return;
#endif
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
#if WITH_EDITOR
    if (Study) { SampleStudy(Viewport); return; }
#endif
    UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
    RenderHandle.Reset();
    auto* PC=Driver.Get();
    if (!PC || !PendingId || PendingId!=Action.Ticket || ShutterFrame!=GFrameCounter ||
        FScreenshotRequest::IsScreenshotRequested() || GIsHighResScreenshot ||
        OutputSize!=Viewport->GetRenderTargetTextureSizeXY()) return;
    if (!FrameReady(*PC)) return;
    RecordView(*PC);
    if (!Draft.PhotoId.IsValid()) return;
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
        UE_LOG(LogTemp,Display,TEXT("FIELD_LENS mm=%.1f horizontal=%.2f focusCm=%.1f f=%.2f bias=%.2f kelvin=%d"),
            Draft.Lens.Mm,Draft.HorizontalFov,Draft.Lens.FocusCm,Draft.Lens.FStop,Draft.Lens.Bias,Draft.Lens.Kelvin);
#endif
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("FieldFormatProof")) && FApp::IsUnattended() &&
        GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_Standalone &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) && int64(OutputSize.X)*OutputSize.Y<=1920*1080)
    {
        // One extra read only for this pixel proof. Hash opaque BGRA from
        // the full view before Unreal reads the requested rectangle.
        TArray<FColor> Full;
        const auto Gate=FieldKit::PrintGate::Fit(Draft.Shape,OutputSize.X,OutputSize.Y);
        if (Gate.Valid() && GetViewportScreenShot(Viewport,Full) && Full.Num()==OutputSize.X*OutputSize.Y)
        {
            FBlake3 Reference;
            for (int32 Y=0;Y<Gate.Height;++Y)
            {
                auto* Line=Full.GetData()+(Gate.Top+Y)*OutputSize.X+Gate.Left;
                for (int32 X=0;X<Gate.Width;++X) Line[X].A=255;
                Reference.Update(Line,Gate.Width*sizeof(FColor));
            }
            UE_LOG(LogTemp,Display,TEXT("FIELD_GATE reference=%s"),*LexToString(Reference.Finalize()));
        }
    }
    if (Draft.ManualLight.IsSet() && FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
    {
        const auto& Post=PC->PlayerCameraManager->GetCameraCacheView().PostProcessSettings;
        UE_LOG(LogTemp,Display,TEXT("FIELD_MANUAL_LIGHT iris=%.5f hz=%.0f iso=%.0f bias=%.2f"),
            Post.DepthOfFieldFstop,Post.CameraShutterSpeed,Post.CameraISO,Post.AutoExposureBias);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FieldCalibration")))
    {
        const auto& Post=PC->PlayerCameraManager->GetCameraCacheView().PostProcessSettings;
        if (Post.AutoExposureMethod!=AEM_Manual || !Post.AutoExposureApplyPhysicalCameraExposure ||
            Post.CameraISO<=0.f || Post.CameraShutterSpeed<=0.f) return;
        UE_LOG(LogTemp,Display,TEXT("FIELD_PLATE iris=%.5f inverseSeconds=%.3f ISO=%.0f bias=%.2f"),
            Post.DepthOfFieldFstop,Post.CameraShutterSpeed,Post.CameraISO,Post.AutoExposureBias);
    }
#endif
    if (Draft.Shape==FieldKit::PrintShape::Full) PC->RequestPhotograph(true);
    else
    {
        const auto Gate=FieldKit::PrintGate::Fit(Draft.Shape,OutputSize.X,OutputSize.Y);
        if (!Gate.Valid()) return;
        const FIntRect Region(Gate.Left,Gate.Top,Gate.Left+Gate.Width,Gate.Top+Gate.Height);
        FieldKit::RequestGate(*PC,Region);
        OutputSize=Draft.Pixels;
    }
    if (!FScreenshotRequest::IsScreenshotRequested())
    {
        Action.Finish(PendingId);
        PendingId=0;
        Notice(TEXT("Shutter unavailable"),true);
        return;
    }
    PendingPath=FScreenshotRequest::GetFilename();
    static const bool TracePrint=FParse::Param(FCommandLine::Get(),TEXT("FieldLatency"));
    if (TracePrint) RequestedAt=FPlatformTime::Seconds();
    ProcessedHandle=FScreenshotRequest::OnScreenshotRequestProcessed().AddUObject(this,&UFieldCamera::CaptureProcessed);
    Draft.Filename=FPaths::GetCleanFilename(PendingPath);
    static const bool WorkerTrial=FParse::Param(FCommandLine::Get(),TEXT("FieldWorker")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended"));
    if (WorkerTrial && !UGameViewportClient::OnScreenshotCaptured().IsBound() &&
        Draft.Filename.Len()==19 && Draft.Filename.StartsWith(TEXT("ScreenShot")) &&
        Draft.Filename.Mid(10,5).IsNumeric() && Draft.Filename.EndsWith(TEXT(".png")))
    {
        const auto* Allow=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenshotDelegate"));
        if (Allow && Allow->GetInt()!=0)
            PixelHandle=UGameViewportClient::OnScreenshotCaptured().AddUObject(this,&UFieldCamera::CapturePixels);
    }
    // Feedback acknowledges the shutter. Only the decoder can confirm a save.
    if (Click && !bSilentShutter && FMath::IsFinite(Definition->ShutterGain) && Definition->ShutterGain>0.f)
        UGameplayStatics::PlaySound2D(this,Click,FMath::Min(Definition->ShutterGain,1.f),1.f,0.f,nullptr,PC,false);
    Notice(TEXT("Checking photograph"));
}

void UFieldCamera::CheckPrint()
{
    if (!PendingId) return;
    if (ShutterFrame!=GFrameCounter) ClearCaptureProbe();
#if WITH_EDITOR
    if (Study)
    {
        if (FPlatformTime::Seconds()-Started>16. || PendingId!=Action.Ticket ||
            !Looking() || !Driver.IsValid() || !CanvasOwner.IsValid()) StopStudy();
        else if (auto* HUD=Cast<AWaymarkHUD>(Driver->GetHUD())) HUD->CaptureFrame=GFrameCounter;
        return;
    }
#endif
    if (FPlatformTime::Seconds()-Started>5. || (PendingPath.IsEmpty() && ShutterFrame!=GFrameCounter))
    {
        UGameViewportClient::OnViewportRendered().Remove(RenderHandle);
        RenderHandle.Reset();
#if WITH_EDITOR
        if (StudyCancel) StudyCancel->store(true);
        FinishingStudy=false;
#endif
        if (Action.Finish(PendingId)) Notice(TEXT("Photograph unverified"),true);
        PendingId=0;
        PendingPath.Reset();
        return;
    }
    if (PendingPath.IsEmpty() || Verifying || FScreenshotRequest::IsScreenshotRequested()) return;
    VerifyPrint({});
}

void UFieldCamera::VerifyPrint(TArray<FColor>&& Integrated,bool FromViewport)
{
    Verifying=true;
    const uint32 Ticket=PendingId;
    const TWeakObjectPtr<UFieldCamera> Self(this);
    const double Queued=FPlatformTime::Seconds();
    Async(EAsyncExecution::ThreadPool,[Self,Ticket,Queued,Path=PendingPath,Size=OutputSize,Pixels=MoveTemp(Integrated),
#if WITH_EDITOR
        Develop=MoveTemp(DevelopStudy),AbortToken=StudyCancel,
#endif
        FromViewport]() mutable {
        const double Worker=FPlatformTime::Seconds();
        double ReadAt=0.;
        FBlake3Hash Hash{};
        FieldKit::PrintHistogram Histogram;
        bool Ok=true;
        FString Temporary;
        TOptional<FBlake3Hash> Expected;
#if WITH_EDITOR
        const auto* Abort=AbortToken.Get();
        if (Develop)
        {
            Ok=!FromViewport && Pixels.Num()>0 && !IsInGameThread() && Abort && Develop(Pixels,*Abort);
            UE_LOG(LogTemp,Display,TEXT("FIELD_DEVELOP worker=%d ok=%d"),int(!IsInGameThread()),int(Ok));
        }
#else
        const std::atomic<bool>* Abort=nullptr;
#endif
        if (Ok && Pixels.Num() && (!Abort || !Abort->load()))
        {
            const double Begin=FPlatformTime::Seconds();
            TArray64<uint8> Bytes;
            Ok=Pixels.Num()==Size.X*Size.Y &&
                FImageUtils::CompressImage(Bytes,TEXT("png"),FImageView(Pixels.GetData(),Size.X,Size.Y)) &&
                Bytes.Num()>0 && Bytes.Num()<32*1024*1024;
            Pixels.Empty();
            const double Encoded=FPlatformTime::Seconds();
            if (Ok && (!Abort || !Abort->load()))
            {
                Expected=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
                const FString Temp=Path+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".tmp");
                TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*Temp,FILEWRITE_NoReplaceExisting));
                Ok=Writer.IsValid();
                if (Ok)
                {
                    Temporary=Temp;
                    Writer->Serialize(Bytes.GetData(),Bytes.Num());
                    Ok=Writer->Close() && !Writer->IsError();
                }
            }
            UE_LOG(LogTemp,Display,TEXT("FIELD_TIME encodedMs=%.2f writeMs=%.2f bytes=%lld"),
                1000.*(Encoded-Begin),1000.*(FPlatformTime::Seconds()-Encoded),Bytes.Num());
        }
        Ok=Ok && (!Abort || !Abort->load()) && FieldPrint::Verify(Temporary.IsEmpty() ? Path : Temporary,
            Size,Hash,Histogram,ReadAt,nullptr,nullptr,Abort);
        if (Expected.IsSet()) Ok=Ok && Hash==Expected.GetValue();
        const double Checked=FPlatformTime::Seconds();
        AsyncTask(ENamedThreads::GameThread,[Self,Ticket,Ok,Hash,Histogram,Temporary,Path,Queued,Worker,ReadAt,Checked,FromViewport]() mutable {
            const double Delivered=FPlatformTime::Seconds();
            auto* Kit=Self.Get();
            if (FromViewport && !Temporary.IsEmpty())
            {
                // Stowing is safe after release. Possession change, timeout
                // or travel retire the ticket. A quick photo has priority.
                auto& Files=IFileManager::Get();
                const auto* Local=Kit ? Kit->Driver.Get() : nullptr;
                Ok=Ok && Kit && Kit->PendingId==Ticket && Kit->PendingPath==Path &&
                    Local && Local->IsLocalController() && Local->GetPawn()==Kit->GetOwner() &&
                    FPlatformTime::Seconds()-Kit->Started<=5.;
                FString Final=Path;
                const auto Busy=[&](const FString& Leaf)
                {
                    return Files.FileExists(*Leaf) || (FScreenshotRequest::IsScreenshotRequested() &&
                        FPaths::GetCleanFilename(Leaf)==FPaths::GetCleanFilename(FScreenshotRequest::GetFilename()));
                };
                if (Ok && Busy(Final))
                {
                    const auto Name=[&](int32 Index)
                    {
                        return FPaths::GetPath(Path)/FString::Printf(TEXT("ScreenShot%05d.png"),Index);
                    };
                    const int32 Next=Unwritten::Photo::Next(-1,[&](int32 I){return Busy(Name(I));});
                    if (Next<0) Ok=false;
                    else Final=Name(Next);
                }
                Ok=Ok && !Busy(Final) && Files.Move(*Final,*Temporary,false,false,false,true);
                if (!Ok) Files.Delete(*Temporary,false,false,true);
                else
                {
                    Kit->Draft.Filename=FPaths::GetCleanFilename(Final);
                    UE_LOG(LogTemp,Display,TEXT("FIELD_WORKER saved=%s size=%dx%d"),
                        *Kit->Draft.Filename,Kit->OutputSize.X,Kit->OutputSize.Y);
                }
                Temporary.Reset();
            }
#if WITH_EDITOR
            // Only this game-thread turn can commit the checked private file.
            // Cancellations, travel and O can win until the no-replace rename.
            if (!Temporary.IsEmpty())
            {
                auto& Files=IFileManager::Get();
                const auto* Local=Kit ? Kit->Driver.Get() : nullptr;
                const auto* HUD=Local ? Cast<AWayfinderHUD>(Local->GetHUD()) : nullptr;
                Ok=Ok && Kit && Kit->FinishingStudy && Kit->PendingId==Ticket &&
                    Kit->PendingPath==Path && Kit->Action.Ticket==Ticket && Kit->Looking() &&
                    Local && Local->IsLocalController() && Local->GetPawn()==Kit->GetOwner() &&
                    Local->GetViewTarget()==Kit->GetOwner() && !Local->IsPaused() && !Local->bShowMouseCursor &&
                    HUD && !HUD->IsFieldMenuOpen() &&
                    FPlatformTime::Seconds()-Kit->Started<=5. &&
                    !FScreenshotRequest::IsScreenshotRequested() && !GIsHighResScreenshot &&
                    Files.Move(*Path,*Temporary,false,false,false,true);
                if (!Ok) Files.Delete(*Temporary,false,false,true);
            }
            if (Kit)
            {
                Kit->StudyCancel.Reset();
                Kit->FinishingStudy=false;
            }
#endif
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
                Kit->Draft.ImageHash=Hash;
                Kit->Draft.Histogram=Histogram;
                Kit->LatestPrint.Reset();
                const FFieldPrint Print=Kit->Draft;
                if (!Print.JournalCaption(Print.Filename,Hash).IsEmpty())
                {
                    Kit->LatestPrint=Print;
                    Kit->LatestBracket=Kit->DraftBracket;
                    if (Kit->RecentPrints.Num()>=16) Kit->RecentPrints.RemoveAt(0,1,EAllowShrinking::No);
                    Kit->RecentPrints.Add(Print);
                    Kit->OnFieldPrint.Broadcast(Print);
#if WITH_EDITOR
                    if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
                    {
                        UE_LOG(LogTemp,Display,TEXT("FIELD_HIST pixels=%u saturated=%u peak=%u"),
                            Histogram.Pixels,Histogram.Saturated,Histogram.Peak);
                        auto Changed=Hash;
                        Changed.GetBytes()[0]^=1;
                        const bool Rejected=Print.JournalCaption(Print.Filename,Changed).IsEmpty() &&
                            Print.JournalCaption(TEXT("other.png"),Hash).IsEmpty();
                        UE_LOG(LogTemp,Display,TEXT("FIELD_NOTE matched=1 staleRejected=%d"),int(Rejected));
                        if (Kit->VerifiedPrints==1) FieldJournalTest::Save(Kit->GetWorld(),Print);
                        auto Data=Print.PackDetails();
                        const int32 Length=Data.Num();
                        const auto Parsed=FFieldPrint::ReadDetails(Print.Filename,Hash,Data);
                        bool Valid=Parsed.IsSet() && Parsed->PhotoId==Print.PhotoId &&
                            Parsed->PackDetails()==Data && !FFieldPrint::ReadDetails(Print.Filename,Changed,Data) &&
                            !FFieldPrint::ReadDetails(TEXT("ScreenShot999999999.png"),Hash,Data);
                        if (Length>12)
                        {
                            Data[Length/2]^=1;
                            Valid=Valid && !FFieldPrint::ReadDetails(Print.Filename,Hash,Data);
                            Data[Length/2]^=1;
                            Data[4]^=1;
                            Valid=Valid && !FFieldPrint::ReadDetails(Print.Filename,Hash,Data);
                            Data[4]^=1;
                            Data.Pop();
                            Valid=Valid && !FFieldPrint::ReadDetails(Print.Filename,Hash,Data);
                        }
                        for (const auto& Previous : Kit->RecentPrints)
                            Valid=Valid && Kit->MatchPrint(Previous.Filename,Previous.ImageHash).IsSet();
                        UE_LOG(LogTemp,Display,TEXT("FIELD_DETAILS valid=%d bytes=%d recent=%d"),
                            int(Valid),Length,Kit->RecentPrints.Num());
                    }
#endif
                }
            }
            if (StillViewing) Kit->Notice(Ok ? TEXT("Photograph saved") : TEXT("Photograph unverified"),!Ok);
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
                int(Ok),Kit->OutputSize.X,Kit->OutputSize.Y,(Completed-Kit->LastRequest)*1000.);
        });
    });
}

void UFieldCamera::RefreshIntent(bool Closing)
{
    auto* PC=Driver.Get();
#if WITH_EDITOR
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("FieldProjection"));
#else
    constexpr bool Probe=false;
#endif
    if (!Probe && !OnFieldViewIntent.IsBound() && !ReadFieldReadiness.IsBound()) return;
    if (Closing)
    {
        FFieldViewIntent End;
        End.Generation=ViewGeneration;
        End.Released=true;
        End.ExpiresAt=FPlatformTime::Seconds();
        OnFieldViewIntent.Broadcast(End);
        if (Probe) UE_LOG(LogTemp,Display,TEXT("FIELD_VIEW release=%u"),ViewGeneration);
        return;
    }
    if (!PC || !PC->PlayerCameraManager || !Lens.Valid()) return;
    const auto& POV=PC->PlayerCameraManager->GetCameraCacheView();
    FFieldViewIntent IntentView;
    IntentView.Generation=ViewGeneration;
    IntentView.Raising=Action.Eye<1.;
    IntentView.Capturing=Action.State==FieldKit::Phase::Capturing;
    IntentView.DesiredHorizontal=Lens.Degrees();
    IntentView.CurrentHorizontal=POV.FOV;
    IntentView.Position=POV.Location;
    IntentView.Rotation=POV.Rotation;
    if (auto* Client=GetWorld()->GetGameViewport(); Client && Client->Viewport)
        IntentView.Output=Client->Viewport->GetRenderTargetTextureSizeXY();
    IntentView.ExpiresAt=FPlatformTime::Seconds()+.35;
    if (IntentView.Output.X>0 && IntentView.Output.Y>0)
        IntentView.CentreScale=Lens.Mm*IntentView.Output.X/Lens.SensorMm;
    if (const auto* Camera=Cast<UFreeGazeCamera>(Coordinator.Get()))
    {
        FGazeIntent GazeIntent;
        FreeGaze::FViewPair Views;
        if (Camera->ReadFrusta(GazeIntent,Views) && GazeIntent.bEquipment &&
            GazeIntent.OutputPixels==IntentView.Output && Views.Frame==GFrameCounter &&
            Views.Current.Frustum.Valid && Views.Predicted.Frustum.Valid)
        {
            IntentView.Views=Views;
            IntentView.Raising=GazeIntent.EyeWeight<1.f || !FMath::IsNearlyEqual(
                IntentView.CurrentHorizontal,IntentView.DesiredHorizontal,.05f);
        }
    }
    OnFieldViewIntent.Broadcast(IntentView);
    if (!IntentView.Capturing) return;
    // Standard photography always uses the current world. This advisory
    // read cannot promote the request to a larger image or stall a shutter.
    Detail=IntentView.Views.IsSet() && !IntentView.Views->Cut &&
        !IntentView.Raising && ReadFieldReadiness.IsBound() ?
        ReadFieldReadiness.Execute(IntentView) : EFieldReadiness::Unknown;
    if (Probe)
        UE_LOG(LogTemp,Display,TEXT("FIELD_VIEW capture=%u frame=%llu frusta=%d cut=%d ready=%d width=%d centre=%.3f fov=%.3f"),
            ViewGeneration,GFrameCounter,int(IntentView.Views.IsSet()),int(!IntentView.Views.IsSet() || IntentView.Views->Cut),
            int(Detail),IntentView.Output.X,IntentView.CentreScale,IntentView.CurrentHorizontal);
}

void UFieldCamera::RecordView(AHorizonController& PC)
{
    const auto& View=PC.PlayerCameraManager->GetCameraCacheView();
    Draft={};
    DraftBracket.Reset();
    if (!Lens.Valid() || !FMath::IsNearlyEqual(float(Lens.Degrees()),View.FOV,.05f) ||
        View.Location.ContainsNaN() || View.Rotation.ContainsNaN()) return;
    DraftBracket=PresentedMark(PC,OutputSize.X,OutputSize.Y);
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("FieldBloom")) && GetWorld()->WorldType==EWorldType::PIE &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")))
    {
        double HeadDepth=0.;
        CentreSurface(PC,&HeadDepth);
        UE_LOG(LogTemp,Display,TEXT("FIELD_STEM_SHUTTER cm=%.4f manual=%d"),HeadDepth,int(ManualFocus));
    }
    if (DraftBracket.IsSet() && FParse::Param(FCommandLine::Get(),TEXT("FieldFlock")))
        UE_LOG(LogTemp,Display,TEXT("FIELD_PRESENTED id=%u u=%.7f v=%.7f"),TrackedId,DraftBracket->X,DraftBracket->Y);
#endif
    if (ManualExposure && !LightMatches(View.PostProcessSettings)) return;
#if WITH_EDITOR
    // A switch back to automatic must take effect in the blended viewport
    // before an ordinary record can be issued in the physical-light trial.
    if (!ManualExposure && HasLightDials() && (ConfirmedLightFrame!=GFrameCounter ||
        (View.PostProcessSettings.bOverride_AutoExposureMethod &&
         View.PostProcessSettings.AutoExposureMethod==AEM_Manual))) return;
#endif
#if WITH_EDITOR
    TracePortraitEye(PC);
#endif
    Draft.PhotoId=FGuid::NewGuid();
    Draft.DetailAtShutter=Detail;
    Draft.Utc=FDateTime::UtcNow();
    Draft.Position=View.Location;
    Draft.Rotation=View.Rotation;
    Draft.Lens=Lens;
    if (ManualExposure) Draft.ManualLight=LightDials;
    Draft.HorizontalFov=View.FOV;
    Draft.Pixels=OutputSize;
    if (PrintFormat!=FieldKit::PrintShape::Full)
    {
        const auto Gate=FieldKit::PrintGate::Fit(PrintFormat,OutputSize.X,OutputSize.Y);
        if (!Gate.Valid()) { Draft.PhotoId.Invalidate(); return; }
        Draft.SourcePixels=OutputSize;
        Draft.Pixels=FIntPoint(Gate.Width,Gate.Height);
        Draft.Shape=PrintFormat;
        Draft.HorizontalFov=float(Gate.Horizontal(View.FOV,OutputSize.X));
        if (DraftBracket.IsSet())
            DraftBracket=FVector2D(Gate.U(DraftBracket->X,OutputSize.X),Gate.V(DraftBracket->Y,OutputSize.X,OutputSize.Y));
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_FORMAT shape=%d source=%dx%d left=%d top=%d size=%dx%d"),
                int(PrintFormat),OutputSize.X,OutputSize.Y,Gate.Left,Gate.Top,Gate.Width,Gate.Height);
#endif
    }
    TActorIterator<AIsland> Island(GetWorld());
    if (Island && Island->Ready)
    {
        Draft.World=Island->WorldId;
        RecordSighting();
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

void UFieldCamera::CloseReview()
{
    if (!ReviewWanted) return;
    if (ReviewCancel) ReviewCancel->store(true);
    ReviewCancel.Reset();
    ReviewWanted=false;
    ReviewMarked=false;
    ReviewAid.Empty();
    ReviewEdges=nullptr;
    ReviewTexture=nullptr;
    ReviewCentre=nullptr;
    InspectCentre=false;
    ++ReviewGeneration;
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
        UE_LOG(LogTemp,Display,TEXT("FIELD_REVIEW closed"));
#endif
}

#if WITH_EDITOR
void UFieldCamera::TestReviewCancellation()
{
    if (!Looking() || Action.State!=FieldKit::Phase::Viewing || ReviewLoading || ReviewWanted) return;
    OpenReview();
    // Cancel on the same game-thread stack. Completion cannot publish
    // before this point, even if the worker has already finished.
    if (ReviewLoading && ReviewWanted)
    {
        UE_LOG(LogTemp,Display,TEXT("FIELD_REVIEW cancelling id=%u"),ReviewGeneration);
        CloseReview();
    }
}
#endif

void UFieldCamera::ToggleReviewMarks()
{
    if (!ReviewWanted || !ReviewTexture || ReviewLoading) return;
    if (!ReviewEdges)
    {
        const int32 W=ReviewTexture->GetSizeX(), H=ReviewTexture->GetSizeY();
        if (W<=0 || H<=0 || ReviewAid.Num()!=int64(W)*H*4) return;
        ReviewEdges=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,ReviewAid);
        if (!ReviewEdges) return;
        ReviewAid.Empty();
        ReviewEdges->NeverStream=true;
        ReviewEdges->SRGB=true;
        ReviewEdges->UpdateResource();
    }
    ReviewMarked=!ReviewMarked;
#if WITH_EDITOR
    if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
        UE_LOG(LogTemp,Display,TEXT("FIELD_AID selected=%d detail=%d id=%u"),
            int(ReviewMarked),int(!ReviewMarked && InspectCentre),ReviewGeneration);
#endif
}

void UFieldCamera::OpenReview()
{
    if (ReviewLoading || Verifying || PendingId) { Notice(TEXT("Photograph busy"),true); return; }
    if (!LatestPrint.IsSet() || LatestPrint->Filename!=FPaths::GetCleanFilename(LatestPrint->Filename) ||
        LatestPrint->JournalCaption(LatestPrint->Filename,LatestPrint->ImageHash).IsEmpty())
    {
        Notice(TEXT("No recent field photograph"),true);
        return;
    }
    const auto Path=FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir()/LatestPrint->Filename);
    const uint32 Id=++ReviewGeneration;
    const TWeakObjectPtr<UFieldCamera> Self(this);
    const auto Cancel=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
    ReviewCancel=Cancel;
    ReviewLoading=ReviewWanted=true;
    ReviewDeadline=FPlatformTime::Seconds()+4.;
    MessageUntil=0.;
    const FVector2D Bracket=LatestBracket.IsSet() ? LatestBracket.GetValue() : FVector2D::ZeroVector;
    const auto& Meter=LatestPrint->Histogram;
    const bool ScanHighlights=int64(Meter.Pixels)!=int64(LatestPrint->Pixels.X)*LatestPrint->Pixels.Y || Meter.Saturated!=0;
    Async(EAsyncExecution::ThreadPool,[Self,Id,Path,Cancel,ScanHighlights,Bracket,Size=LatestPrint->Pixels,Expected=LatestPrint->ImageHash]{
        double ReadAt=0.;
        FBlake3Hash Hash{};
        FieldKit::PrintHistogram Stats;
        FieldPrint::FPreview Small;
        Small.ScanHighlights=ScanHighlights;
        Small.Bracket=Bracket;
        const bool Valid=FieldPrint::Verify(Path,Size,Hash,Stats,ReadAt,&Small,&Expected,&Cancel.Get());
        AsyncTask(ENamedThreads::GameThread,[Self,Id,Expected,Valid,Small=MoveTemp(Small)]() mutable {
            auto* Kit=Self.Get();
            if (!Kit) return;
            Kit->ReviewLoading=false;
            if (Id!=Kit->ReviewGeneration || !Kit->ReviewWanted)
            {
#if WITH_EDITOR
                if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
                    UE_LOG(LogTemp,Display,TEXT("FIELD_REVIEW discarded id=%u"),Id);
#endif
                return;
            }
            auto* PC=Kit->Driver.Get();
            if (!PC || PC->GetPawn()!=Kit->GetOwner() || !Kit->Looking() || !Kit->HasFieldWindow() ||
                !Kit->LatestPrint.IsSet() || Kit->LatestPrint->ImageHash!=Expected ||
                Kit->Action.State!=FieldKit::Phase::Viewing)
            {
                Kit->CloseReview();
                return;
            }
            if (Valid && FPlatformTime::Seconds()<=Kit->ReviewDeadline)
                Kit->ReviewTexture=UTexture2D::CreateTransient(Small.SizeX,Small.SizeY,PF_B8G8R8A8,NAME_None,Small.RawData);
            if (!Kit->ReviewTexture)
            {
                Kit->CloseReview();
                Kit->Notice(TEXT("Preview unavailable"),true);
                return;
            }
            if (!Small.Centre.IsEmpty())
            {
                Kit->ReviewCentre=UTexture2D::CreateTransient(Small.CentreSize.X,Small.CentreSize.Y,
                    PF_B8G8R8A8,NAME_None,Small.Centre);
                if (auto* CentreTexture=Kit->ReviewCentre.Get())
                {
                    CentreTexture->NeverStream=true;
                    CentreTexture->SRGB=true;
                    CentreTexture->Filter=TF_Nearest;
                    CentreTexture->UpdateResource();
                }
            }
            Kit->ReviewAid=MoveTemp(Small.Aid);
            Kit->ReviewTexture->NeverStream=true;
            Kit->ReviewTexture->SRGB=true;
            Kit->ReviewTexture->UpdateResource();
#if WITH_EDITOR
            if (FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
            {
                UE_LOG(LogTemp,Display,TEXT("FIELD_REVIEW verified=%dx%d"),Small.SizeX,Small.SizeY);
                if (Kit->LatestBracket.IsSet())
                    UE_LOG(LogTemp,Display,TEXT("FIELD_DETAIL subject x=%d y=%d"),Small.DetailOrigin.X,Small.DetailOrigin.Y);
                UE_LOG(LogTemp,Display,TEXT("FIELD_AID prepared=%lld id=%u"),Kit->ReviewAid.Num(),Id);
                UE_LOG(LogTemp,Display,TEXT("FIELD_MARKS edges=%u highlights=%u"),Small.Marks.Edges,Small.Marks.Highlights);
            }
#endif
        });
    });
}
