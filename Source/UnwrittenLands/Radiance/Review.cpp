#include "Review.h"

#if !UE_BUILD_SHIPPING
#include "FieldReview.h"
#include "LightReadback.h"
#include "Readback.h"
#include "CrystalFrame.h"
#include "CanopyDepth.h"
#include "TemporalVelocityRender.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Raster.h"
#include "Misc/Parse.h"
#include "Rendering/SlateRenderer.h"
#include "RenderingThread.h"
#include "ScaleReview.h"
#include "SceneViewExtension.h"
#include "SceneViewExtensionContext.h"
#include "Slate/SlateViewportProvider.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

namespace Radiance
{
namespace
{
struct FPrevious
{
    uint64 Frame = MAX_uint64;
    FIntRect Rect;
    FMatrix Camera;
    TArray<FPoint> Points;
};

FVector2D Project(const FMatrix& Camera, const FVector& Location, const FIntRect& Rect, double& Depth)
{
    const FVector4 Clip = Camera.TransformFVector4(FVector4(Location, 1.));
    Depth = Clip.W;
    if (!(Depth > 0.)) return FVector2D(-1.,-1.);
    return FVector2D(Rect.Min.X + (.5 + .5*Clip.X/Clip.W)*Rect.Width(),
                     Rect.Min.Y + (.5 - .5*Clip.Y/Clip.W)*Rect.Height());
}

float Setting(const TCHAR* Name)
{
    const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
    return Var ? Var->GetFloat() : -1.f;
}

void ReportView(const FSceneView& V, const FSubmission& Data, const FIntRect& Rect)
{
    const auto& F = *V.Family;
    const auto& P = V.FinalPostProcessSettings;
    const auto& O = V.UnscaledViewRect;
    const auto& Options = V.SceneViewInitOptions;
    // Same rounding as FViewInfo::GetSecondaryViewRectSize in installed 5.9.
    const FIntPoint S(FMath::CeilToInt(O.Width()*F.SecondaryViewFraction*Options.OverscanResolutionFraction),
                      FMath::CeilToInt(O.Height()*F.SecondaryViewFraction*Options.OverscanResolutionFraction));
    const auto Jitter = V.ViewMatrices.GetTemporalAAJitter();
    const auto* Target = F.RenderTarget;
    const auto Size = Target ? Target->GetSizeXY() : FIntPoint::ZeroValue;
    UE_LOG(LogTemp, Display, TEXT("RAD_VIEW f=%llu key=%u time=%.6f primary=%d,%d,%d,%d secondary=%d,%d output=%d,%d,%d,%d target=%d,%d scale=%.5f overscan=%.5f crop=%.5f dpi=%.4f mode=%d dynamic=%d aa=%d method=%d historyPct=%.2f historySamples=%.1f cut=%d jitter=%.8f,%.8f fov=%.4f blur=%.5f blurMax=%.3f blurShow=%d blurQuality=%.0f dofShow=%d dofQuality=%.0f focus=%.3f iris=%.3f evBias=%.5f exposure=%.8f luminance=%.8f hdr=%d hdrTarget=%d format=%d gamut=%d"),
        Data.Frame, V.GetViewKey(), Data.Time, Rect.Min.X, Rect.Min.Y, Rect.Width(), Rect.Height(), S.X, S.Y,
        O.Min.X, O.Min.Y, O.Width(), O.Height(), Size.X, Size.Y, F.SecondaryViewFraction, Options.OverscanResolutionFraction,
        Options.CropFraction, Data.Dpi, Data.WindowMode, Data.Dynamic, int32(V.AntiAliasingMethod),
        int32(V.PrimaryScreenPercentageMethod), Setting(TEXT("r.TSR.History.ScreenPercentage")),
        Setting(TEXT("r.TSR.History.SampleCount")), int32(V.bCameraCut), Jitter.X, Jitter.Y, V.FOV,
        P.MotionBlurAmount, P.MotionBlurMax, int32(F.EngineShowFlags.MotionBlur), Setting(TEXT("r.MotionBlurQuality")),
        int32(F.EngineShowFlags.DepthOfField), Setting(TEXT("r.DepthOfFieldQuality")), P.DepthOfFieldFocalDistance,
        P.DepthOfFieldFstop, P.AutoExposureBias, V.GetLastEyeAdaptationExposure(), V.GetLastAverageSceneLuminance(),
        int32(F.bIsHDR), Target ? int32(Target->GetSceneHDREnabled()) : -1,
        Target ? int32(Target->GetDisplayOutputFormat()) : -1, Target ? int32(Target->GetDisplayColorGamut()) : -1);
}

struct FObservation
{
    FSubmission Data;
    TMap<uint32, FPrevious> History;
    FReadQueue Reads;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    FLightQueue Light;
    Canopy::FQueue Crown;
    TemporalVelocity::FQueue VelocityWitness;
#endif

    void BackBuffer(SWindow& Window, ISlateViewportProvider& Provider)
    {
        if (!IsInRenderingThread() || &Window != Data.Window) return;
        if (const FRHITexture* Buffer = Provider.GetBackBufferResource())
        {
            const auto& Desc = Buffer->GetDesc();
            UE_LOG(LogTemp, Display, TEXT("RAD_BUFFER f=%llu size=%d,%d format=%d time=%.6f"),
                Data.Frame, Desc.Extent.X, Desc.Extent.Y, int32(Desc.Format), FPlatformTime::Seconds());
        }
        Data.Window = nullptr;
    }

    void Observe(FRDGBuilder& Graph, const FSceneView& V)
    {
        const uint32 Key = V.GetViewKey();
        const auto Rect = UE::FXRenderingUtils::GetRawViewRectUnsafe(V);
        if (Data.Frame != V.Family->FrameCounter)
        {
            UE_LOG(LogTemp, Warning, TEXT("RAD_DROP f=%llu key=%u reason=submission"), V.Family->FrameCounter, Key);
            return;
        }
        Reads.Drain(Data.Frame);
        ReportView(V, Data, Rect);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Crown.Observe(Graph, V, Rect);
        VelocityWitness.Observe(Graph,V,Rect,Data.VelocityPhase);
        CrystalFrame(Reads, Graph, V, Rect);
        // Keep submitted eye receipts only. Neither motion probes nor lighting
        // readbacks belong in the paired no-screenshot performance walk.
        static const bool TimedCrossing=FParse::Param(FCommandLine::Get(),TEXT("CanopyPace")) &&
            FParse::Param(FCommandLine::Get(),TEXT("LivingCanopyWalk"));
        if (TimedCrossing) return;
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (!Light.Pending.IsEmpty()) Light.Drain(Data.Frame);
        if (Data.bWireSites)
        {
            UE_LOG(LogTemp,Display,TEXT("RAD_WIRE_TSR f=%llu key=%u flicker=%.0f resurrection=%.0f thin=%.0f"),
                Data.Frame,Key,Setting(TEXT("r.TSR.ShadingRejection.Flickering")),
                Setting(TEXT("r.TSR.Resurrection")),Setting(TEXT("r.TSR.ThinGeometryDetection")));
        }
        if (Data.bLight) Light.Queue(Graph, V, Rect, Data.bWetSites, Data.bWireSites);
#endif
        if (Data.Points.IsEmpty() || !Key || V.GetFeatureLevel() < ERHIFeatureLevel::SM5 ||
            !V.ViewMatrices.IsPerspectiveProjection() || V.StereoPass != EStereoscopicPass::eSSP_FULL) return;

        if (History.Num() >= 8 && !History.Contains(Key)) History.Reset();
        FPrevious& Last = History.FindOrAdd(Key);
        const bool ViewGap = Last.Frame == MAX_uint64 || Last.Frame+1 != Data.Frame || Last.Rect != Rect;
        const bool Consecutive = !V.bCameraCut && !ViewGap;
        const FMatrix Camera = V.ViewMatrices.GetWorldToView()*V.ViewMatrices.GetViewToClipNoAA();
        const auto* Textures = UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
            Graph, MakeStridedView(sizeof(FSceneView), &V, 1), V.GetFeatureLevel(), ESceneTextureSetupMode::SceneDepth);
        FRDGTextureRef Depth = Textures ? (*Textures)->SceneDepthTexture : nullptr;
        FRDGTextureRef Motion = UE::FXRenderingUtils::GetSceneVelocityTexture(V);
        for (const auto& Point : Data.Points)
        {
            const FVector World = Point.Transform.TransformPosition(Point.Local);
            double Z, Unused;
            const FVector2D Now = Project(Camera, World, Rect, Z);
            if (!(Z > 0.) || !FMath::IsFinite(Z) || Now.ContainsNaN()) continue;
            const FVector2D Raster = Project(V.ViewMatrices.GetWorldToClip(), World, Rect, Unused);
            if (Raster.ContainsNaN() || Raster.X < Rect.Min.X || Raster.X >= Rect.Max.X ||
                Raster.Y < Rect.Min.Y || Raster.Y >= Rect.Max.Y) continue;
            const auto* SameSource = Last.Points.FindByPredicate([&](const FPoint& P)
            {
                return Point.Generation == P.Generation && Point.Tag == P.Tag &&
                    (!Point.bHem || (P.bHem && Point.Triangle == P.Triangle && Point.bBound == P.bBound));
            });
            const auto* Old = Consecutive ? SameSource : nullptr;
            FVector2D Full = FVector2D::ZeroVector, Rigid = FVector2D::ZeroVector;
            bool Pair = false;
            if (Old)
            {
                double FullZ, RigidZ;
                Full = Now-Project(Last.Camera, Old->Transform.TransformPosition(Old->Local), Rect, FullZ);
                Rigid = Now-Project(Last.Camera, Old->Transform.TransformPosition(Point.Local), Rect, RigidZ);
                Pair = FullZ > 0 && RigidZ > 0 && !Full.ContainsNaN() && !Rigid.ContainsNaN();
            }
            const auto Anchor = Project(Camera, Point.Transform.TransformPosition(Point.Anchor), Rect, Unused);
            double Diameter = 0.;
            FString ShapeLog;
            if (Point.bRing)
            {
                for (int32 I = 0; I < 4; ++I)
                {
                    const auto A = Project(Camera, Point.Transform.TransformPosition(Point.Shape.Local[I]), Rect, Unused);
                    const auto B = Project(Camera, Point.Transform.TransformPosition(Point.Shape.Local[I+4]), Rect, Unused);
                    Diameter = FMath::Max(Diameter, (A-B).Size());
                }
            }
            if (Point.bRing || Point.bHem)
            {
                const auto Input = Point.bHem ?
                    Point.Hem.Compare(Pair ? &Old->Hem : nullptr, Pair ? &Old->Transform : nullptr) :
                    Point.Shape.Compare(Pair ? &Old->Shape : nullptr, Pair ? &Old->Transform : nullptr);
                // This timestamp can lag and is observed after Publish. It is
                // evidence about visibility, not the adapter's reset decision.
                const int32 Advanced = Old && Point.ScreenTime >= 0.f && Old->ScreenTime >= 0.f
                    ? int32(Point.ScreenTime > Old->ScreenTime) : -1;
                ShapeLog = FString::Printf(TEXT(" uvRequest=%d uvBound=%d uvReset=%d uvViewGap=%d uvSourceGap=%d uvScreenAdvance=%d uvFinite=%d uvMaxCm=%.8f uvRefCm=%.8f uvErrCm=%.8f uvWorst=%d"),
                    int32(Point.bRequested), int32(Point.bBound), int32(Point.bReset), int32(ViewGap),
                    int32(!SameSource), Advanced, int32(Input.bFinite && !Point.bInvalidUV),
                    Input.Submitted, Input.Expected, Input.Error, Input.Worst);
                // Compare only visibility clocks across a reset. Never use a
                // discarded shape, and never resolve an object on this thread.
                if (Point.bReset && Consecutive)
                {
                    const auto* Clock = Last.Points.FindByPredicate([&](const FPoint& P)
                    {
                        return P.Tag == Point.Tag && P.Component == Point.Component && P.Vertex == Point.Vertex;
                    });
                    if (Clock)
                        ShapeLog += FString::Printf(TEXT(" uvResetClock=%.9g,%.9g"), Clock->ScreenTime, Point.ScreenTime);
                }
                if (Point.bHem)
                    ShapeLog += FString::Printf(TEXT(" uvTriangle=%d,%d,%d"),
                        Point.Triangle.X, Point.Triangle.Y, Point.Triangle.Z);
            }
            // Diagnostic only. Use the same current World position and
            // unjittered projection for both cameras. Missing is not zero.
            static const bool SplitViewMotion = FParse::Param(FCommandLine::Get(), TEXT("O11MotionSplit"));
            if (SplitViewMotion && Pair)
            {
                double PriorViewZ;
                const FVector2D ViewDelta = Now-Project(Last.Camera, World, Rect, PriorViewZ);
                if (PriorViewZ > 0. && FMath::IsFinite(PriorViewZ) && !ViewDelta.ContainsNaN())
                    ShapeLog += FString::Printf(TEXT(" viewDelta=%.5f,%.5f"), ViewDelta.X, ViewDelta.Y);
            }
            UE_LOG(LogTemp, Display, TEXT("RAD_POINT f=%llu key=%u tag=%s gen=%u vertex=%d pair=%d xy=%.5f,%.5f raster=%.5f,%.5f z=%.5f anchor=%.5f,%.5f diameter=%.5f full=%.5f,%.5f rigid=%.5f,%.5f%s"),
                Data.Frame, Key, *Point.Tag.ToString(), Point.Generation, Point.Vertex, int32(Pair), Now.X, Now.Y,
                Raster.X, Raster.Y, Z, Anchor.X, Anchor.Y, Diameter, Full.X, Full.Y, Rigid.X, Rigid.Y, *ShapeLog);
            Reads.Queue(Graph, V, Rect, Point.Tag, FIntPoint(FMath::FloorToInt(Raster.X),
                FMath::FloorToInt(Raster.Y)), Motion, Depth);
        }
        Last = {Data.Frame, Rect, Camera, Data.Points};
    }
};

class FReview final : public FSceneViewExtensionBase
{
public:
    explicit FReview(const FAutoRegister& Key) : FSceneViewExtensionBase(Key) {}

    TMap<FName,FSource> Sources;
    uint32 Serial = 0;
    // One longer editor-only light study includes a full transition to moonlight.
    int32 Remaining =
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        TemporalVelocity::Requested() ? 8000 :
#endif
#if WITH_EDITOR
        FParse::Param(FCommandLine::Get(),TEXT("ForestClimate")) &&
        FParse::Param(FCommandLine::Get(),TEXT("HeightStudy")) ? 4600 :
#endif
        MaxFrames;
    FDelegateHandle Present;
    TSharedRef<FObservation, ESPMode::ThreadSafe> Render = MakeShared<FObservation, ESPMode::ThreadSafe>();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    TemporalVelocity::FWindHistory CollectionWindHistory;
    TWeakObjectPtr<UWorld> CollectionWindWorld;
#endif


    bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
    {
        return IsInGameThread() && Remaining > 0 && Context.Viewport && GEngine &&
            GEngine->GameViewport && GEngine->GameViewport->Viewport == Context.Viewport;
    }

    void BeginRenderViewFamily(FSceneViewFamily& Family) override
    {
        if (!Family.bIsMainViewFamily || Remaining <= 0 || !GEngine || !GEngine->GameViewport) return;
        --Remaining;
        FSubmission Next;
        Next.Frame = Family.FrameCounter;
        Next.Time = FPlatformTime::Seconds();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        ReviewScale(GEngine->GameViewport->GetWorld(), Next.Frame);
        Next.VelocityPhase=TemporalVelocity::Snapshot();
        if(TemporalVelocity::Requested()){
            // Actual core ticker is after GEngine->Tick/viewport submission in
            // UE5.9; admit only its exact next main-view family. Retain both
            // independent frame identities, no synthetic owner interpolation.
            Next.VelocityPhase.ValidSubmission=Next.VelocityPhase.Serial!=0&&TemporalVelocity::OwnerTickForFamily(Next.VelocityPhase.Frame,Next.Frame);
            Next.VelocityPhase.SubmittedFrame=Next.VelocityPhase.ValidSubmission?Next.Frame:0;
            UWorld* ViewWorld=GEngine->GameViewport->GetWorld();
            if(CollectionWindWorld.Get()!=ViewWorld){CollectionWindHistory={};CollectionWindWorld=ViewWorld;}
            FLinearColor CollectionValue=FLinearColor::Black;bool ReadCollection=false;
            if(Next.VelocityPhase.Serial&&ViewWorld)
                if(auto* Asset=FindObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.MPC_LivingGroundWind")))
                    if(auto* Instance=ViewWorld->GetParameterCollectionInstance(Asset))
                        ReadCollection=Instance->GetVectorParameterValue(FName(TEXT("WindVelocity")),CollectionValue);
            Next.VelocityPhase.Collection=CollectionWindHistory.Observe(Next.Frame,Next.VelocityPhase.Serial,ReadCollection,CollectionValue.R,CollectionValue.G);
            if(Next.VelocityPhase.Serial&&Next.VelocityPhase.Collection.Current.Valid){
                const auto& Pair=Next.VelocityPhase.Collection;
                UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_MPC_SUBMIT serial=%llu frame=%llu current=%.9g,%.9g previous_valid=%d previous_frame=%llu previous=%.9g,%.9g gpu_constant_claim=0"),
                    Next.VelocityPhase.Serial,Next.Frame,Pair.Current.X,Pair.Current.Y,int32(Pair.Previous.Valid),Pair.Previous.Frame,Pair.Previous.X,Pair.Previous.Y);
            }
        }
#endif
        FDynamicResolutionStateInfos Info;
        GEngine->GetDynamicResolutionCurrentStateInfos(Info);
        Next.Dynamic = int32(Info.Status);
        auto* Client = GEngine->GameViewport.Get();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FieldEnabled(Client->GetWorld(), Family))
        {
            ReviewField(Client->GetWorld(), Family);
            Next.bLight = CaptureLight(Next.Frame);
            Next.bWetSites = Next.bLight && FParse::Param(FCommandLine::Get(),TEXT("RadianceLightWet"));
            Next.bWireSites = Next.bLight && FParse::Param(FCommandLine::Get(),TEXT("RadianceLightWire"));
        }
#endif
        if (Client->Viewport) Next.WindowMode = int32(Client->Viewport->GetWindowMode());
#if UE_BUILD_DEVELOPMENT
        // Engine estimates and requests, not panel measurements. Record
        // them on the game thread for the same family as RAD_VIEW.
        static const bool LogOutput = FParse::Param(FCommandLine::Get(), TEXT("RadianceOutput"));
        if (LogOutput && Client->Viewport && Next.Frame)
        {
            const FViewport& Screen = *Client->Viewport;
            UE_LOG(LogTemp, Display, TEXT("RAD_DISPLAY f=%llu requested=%.0f configPeak=%.1f overridePeak=%.0f minNits=%.6f maxNits=%.3f fullNits=%.3f whiteNits=%.3f whiteMode=%.0f uiMode=%.0f uiNits=%.3f uiLevel=%.4f aces=%.0f"),
                Next.Frame,Setting(TEXT("r.HDR.EnableHDROutput")),Setting(TEXT("r.HDR.Display.MaxLuminance")),
                Setting(TEXT("r.HDR.Display.OverrideOSMaxLuminance")),Screen.GetMinimumLuminanceInNits(),
                Screen.GetMaximumLuminanceInNits(),Screen.GetMaximumFullFrameLuminanceInNits(),
                Screen.GetHDRPaperWhiteInNits(),Setting(TEXT("r.HDR.PaperWhite.Mode")),
                Setting(TEXT("r.HDR.UI.Luminance.Mode")),Setting(TEXT("r.HDR.UI.Luminance")),
                Setting(TEXT("r.HDR.UI.Level")),Setting(TEXT("r.HDR.Aces.Version")));
        }
#endif
        if (auto Window = Client->GetWindow())
        {
            Next.Window = Window.Get();
            Next.Dpi = Window->GetDPIScaleFactor();
        }
        for (auto It = Sources.CreateIterator(); It; ++It)
        {
            FPoint Point{};
            if (!It.Value().Mesh.IsValid()) It.RemoveCurrent();
            else if (Sample(It.Value(), It.Key(), Point, Serial)) Next.Points.Add(Point);
            else It.Value().Generation = ++Serial;
        }
        ENQUEUE_RENDER_COMMAND(SubmitRadiancePoints)(
            [State = Render, Snapshot = MoveTemp(Next)](FRHICommandListImmediate&) mutable
            {
                State->Data = MoveTemp(Snapshot);
            });
    }

    void PrePostProcessPass_RenderThread(FRDGBuilder& Graph, const FSceneView& View,
                                         const FPostProcessingInputs&) override
    {
        if (View.Family && View.Family->bIsMainViewFamily && View.bIsGameView && View.bIsViewInfo &&
            !View.bIsSceneCapture && !View.bIsReflectionCapture && !View.bIsPlanarReflection &&
            !View.bIsVirtualTexture && !View.CustomRenderPass && !View.Family->EngineShowFlags.HitProxies)
            Render->Observe(Graph, View);
    }
};

TSharedPtr<FReview, ESPMode::ThreadSafe> Review;
FDelegateHandle Startup;

void RegisterReview()
{
    if (Review || !GEngine || !GEngine->ViewExtensions) return;
    Review = FSceneViewExtensions::NewExtension<FReview>();
    if (FSlateApplication::IsInitialized())
        if (auto* Renderer = FSlateApplication::Get().GetRenderer())
            Review->Present = Renderer->OnBackBufferReadyToPresent().AddSP(Review->Render, &FObservation::BackBuffer);
    UE_LOG(LogTemp, Display, TEXT("RAD_START frames=%d tracks=%d"), Review->Remaining, MaxTracks);
}
}

void Start()
{
    check(IsInGameThread());
    if (Review || Startup.IsValid() || !FParse::Param(FCommandLine::Get(), TEXT("RadianceReview"))) return;
    if (GEngine && GEngine->ViewExtensions) RegisterReview();
    else Startup = FCoreDelegates::GetOnPostEngineInit().AddStatic(&RegisterReview);
}

void Track(const UProceduralMeshComponent* Mesh, int32 Section, int32 Vertex, FName Tag, bool bReset)
{
    if (!Review || Review->Remaining <= 0) return;
    check(IsInGameThread());
    if (!Mesh || Section < 0 || Vertex < 0) { Review->Sources.Remove(Tag); return; }
    if (Review->Sources.Num() >= MaxTracks && !Review->Sources.Contains(Tag)) return;
    FSource& Source = Review->Sources.FindOrAdd(Tag);
    if (bReset || Source.Mesh.Get() != Mesh || Source.Section != Section || Source.Vertex != Vertex)
        Source = {Mesh, Section, Vertex, ++Review->Serial};
    Source.bPendingReset |= bReset;
}

void Stop()
{
    check(IsInGameThread());
    StopRaster();
    if (Startup.IsValid())
    {
        FCoreDelegates::GetOnPostEngineInit().Remove(Startup);
        Startup.Reset();
    }
    if (!Review) return;
    if (Review->Present.IsValid() && FSlateApplication::IsInitialized())
        if (auto* Renderer = FSlateApplication::Get().GetRenderer())
            Renderer->OnBackBufferReadyToPresent().Remove(Review->Present);
    // Retain readbacks through graph execution. Never wait for a GPU sample
    // in play. Unsignaled tail samples are missing data, never zero velocity.
    Review->Remaining = 0;
    FlushRenderingCommands();
    ENQUEUE_RENDER_COMMAND(FinishRadianceReview)(
        [State = Review->Render](FRHICommandListImmediate&)
        {
            State->Reads.Drain(MAX_uint64);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            State->Crown.Drain(MAX_uint64);
            State->Light.Drain(MAX_uint64);
            if (!State->Light.Pending.IsEmpty())
                UE_LOG(LogTemp, Warning, TEXT("RAD_LIGHT_DROP reason=pending count=%d"), State->Light.Pending.Num());
#endif
            UE_LOG(LogTemp, Display, TEXT("RAD_STOP pending=%d"), State->Reads.Pending.Num());
            State->Reads.Pending.Reset();
        });
    FlushRenderingCommands();
    Review.Reset();
}
}
#endif
