#include "Raster.h"

#if UE_BUILD_DEVELOPMENT
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FXRenderingUtils.h"
#include "HAL/CriticalSection.h"
#include "HAL/IConsoleManager.h"
#include "TemporalUpscaler.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/CoreDelegates.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SceneViewExtensionContext.h"
#include "UnrealClient.h"
#include "RenderGraphUtils.h"
#include "RenderGraphBuilder.h"
#include "RenderingThread.h"
#include "../WildwoodStudio/StudioLightingStudy.h"
#include "ForestSampler.h"
#include "HanamiPrimaryDepthRender.h"
#include "HanamiTerrainRawRender.h"
#include "../WildwoodStudio/StudioHanamiCanonicalTransport.h"
#include "../WildwoodStudio/StudioHanamiPreview02Native.h"

namespace Radiance
{
namespace
{
// Only the confirmed window format can select a transfer. Encode absolute
// scene-output values before Slate composites the separate interface white.
TAtomic<uint32> Steps(0);
TAtomic<uint64> ForestRequest(0);
void Reference(FRDGBuilder& Graph,const FRenderTarget& Target,uint32 Values)
{
    const auto Output=Target.GetDisplayOutputFormat();
    const bool Linear=Output==EDisplayOutputFormat::HDR_ACES_1000nit_ScRGB ||
        Output==EDisplayOutputFormat::HDR_ACES_2000nit_ScRGB;
    const bool PQ=Output==EDisplayOutputFormat::HDR_ACES_1000nit_ST2084 ||
        Output==EDisplayOutputFormat::HDR_ACES_2000nit_ST2084;
    if ((!Linear && !PQ) || !Target.GetSceneHDREnabled()) return;
    auto* Surface=Target.GetRenderTargetTexture(Graph);
    if (!Surface || Surface->Desc.Format!=(Linear ? PF_FloatRGBA : PF_A2B10G10R10)) return;
    const FIntPoint Size=Surface->Desc.Extent;
    if (Size.X<640 || Size.Y<360) return;
    const float MaxNits=float(Values>>16), White=float(Values&65535);
    const int32 W=Size.X/30,H=Size.Y/25,X=Size.X-7*W;
    auto Patch=[&](int32 Col,int32 Row,float Nits)
    {
        const int32 L=X+Col*W,T=2*H+Row*H;
        // SMPTE ST 2084, or the Windows scRGB 80-nit reference white.
        const double V=FMath::Pow(double(Nits)/10000.,2610./16384.);
        const float Code=Linear ? Nits/80.f :
            float(FMath::Pow((3424./4096.+2413./128.*V)/(1.+2392./128.*V),2523./32.));
        AddClearRenderTargetPass(Graph,Surface,FLinearColor(Code,Code,Code,1.f),FIntRect(L,T,L+W,T+H));
    };
    constexpr float Dark[]={0.f,.005f,.02f,.05f,.1f,1.f};
    for (int32 I=0;I<6;++I)
    {
        Patch(I,0,Dark[I]);
        Patch(I,1,White*(.75f+.05f*I));
        Patch(I,2,MaxNits*(.75f+.05f*I));
    }
}

struct FRasterSample
{
    FForestReading Forest;
#if WITH_EDITOR
    FStudioTransportSample Transport;
#endif
    float Luminance=-1.f;
    uint64 Frame=0;
    const FRenderTarget* Target=nullptr; // compare identities only
    const FSceneInterface* Scene=nullptr;
    FIntPoint Input=FIntPoint::ZeroValue;
    FIntPoint Output=FIntPoint::ZeroValue;
};

UGameViewportClient* LocalViewport()
{
    auto* Client=GEngine ? GEngine->GameViewport.Get() : nullptr;
    if (!Client || !Client->Viewport || Client->Viewport->GetClient()!=Client) return nullptr;
    const auto* World=Client->GetWorld();
    return World && World->WorldType==EWorldType::Game && World->Scene ? Client : nullptr;
}

class FDeviceRaster final : public FSceneViewExtensionBase
{
    FCriticalSection Gate;
    FRasterSample Latest;
    FForestSampler Meter;
#if WITH_EDITOR
    // Render-thread only, submitted by value before corresponding family.
    HanamiDepth::FPrimaryDepthQueue HanamiDepthQueue;
    HanamiTerrainRaw::FQueue TerrainRawQueue;
    uint64 TerrainRawFrame=0;const FSceneInterface* TerrainRawScene=nullptr;const FRenderTarget* TerrainRawTarget=nullptr;
    uint64 TransportFrame=0,TransportLastSample=0,TransportStart=0;
    uint32 TransportEpoch=0;bool TransportReset=false;bool CanonicalTransportFrame=false;
    const FSceneInterface* TransportScene=nullptr;
    const FRenderTarget* TransportTarget=nullptr;
    bool MatchesTransport(const FSceneViewFamily& Family)const
    {return TransportFrame==Family.FrameCounter&&TransportScene==Family.Scene&&TransportTarget==Family.RenderTarget;}
#endif

public:
    explicit FDeviceRaster(const FAutoRegister& Key) : FSceneViewExtensionBase(Key) {}

    bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
    {
        if (!IsInGameThread() || !Context.Viewport) return false;
        const auto* Client=LocalViewport();
        return Client && Client->Viewport==Context.Viewport;
    }

    void SetupView(FSceneViewFamily& Family,FSceneView& View) override
    {
#if WITH_EDITOR
        auto* Client=LocalViewport();
        if(Client&&Client->GetWorld())WildwoodStudio::ConfigureGIScreenTraceView(*Client->GetWorld(),Family,View);
#endif
    }
    void BeginRenderViewFamily(FSceneViewFamily& Family) override
    {
#if WITH_EDITOR
        auto* Client=LocalViewport();
        if(Client&&Client->GetWorld()&&WildwoodStudio::HanamiPreview02RichVisual()&&
            WildwoodStudio::HanamiPreview02GroupPhase()==WildwoodStudio::HanamiPreview02::GroupPhase::Geography&&
            FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPreview02TerrainRaw"))&&Family.bIsMainViewFamily&&Family.Views.Num()==1&&
            Family.Scene==Client->GetWorld()->Scene&&Family.RenderTarget==Client->Viewport&&Family.Views[0]&&Family.Views[0]->bIsGameView&&!Family.Views[0]->bIsSceneCapture){
            ENQUEUE_RENDER_COMMAND(SubmitTerrainRawFamily)([this,Frame=Family.FrameCounter,Scene=Family.Scene,Target=Family.RenderTarget](FRHICommandListImmediate&){TerrainRawFrame=Frame;TerrainRawScene=Scene;TerrainRawTarget=Target;});
        }
        WildwoodStudio::FStudioTransportIdentity Identity;
        if(!Client||!Client->GetWorld()||!WildwoodStudio::ConfigureLightTransport(*Client->GetWorld(),Family,&Identity))return;
        const auto* PC=Client->GetWorld()->GetFirstPlayerController();
        const bool Canonical=PC&&PC->GetViewTarget()!=PC->GetPawn()&&WildwoodStudio::CanonicalTransport::Matches(*PC,Family);
        // The main family retains this extension through its render commands.
        ENQUEUE_RENDER_COMMAND(SubmitStudioTransport)([this,Frame=Family.FrameCounter,Scene=Family.Scene,Target=Family.RenderTarget,Identity,Canonical](FRHICommandListImmediate&)
        {if(TransportEpoch!=Identity.Epoch||TransportScene!=Scene||TransportTarget!=Target){TransportReset=true;TransportLastSample=0;}
            CanonicalTransportFrame=Canonical;TransportFrame=Frame;TransportScene=Scene;TransportTarget=Target;TransportEpoch=Identity.Epoch;TransportStart=Identity.StartFrame;});
#endif
    }

    void PrePostProcessPass_RenderThread(FRDGBuilder& Graph,const FSceneView& V,const FPostProcessingInputs&) override
    {
        if (!V.Family || !V.Family->bIsMainViewFamily || V.Family->Views.Num()!=1 ||
            V.Family->Views[0]!=&V || !V.Family->EngineShowFlags.Rendering || V.Family->EngineShowFlags.HitProxies ||
            !V.bIsViewInfo || !V.bIsGameView || V.bIsSceneCapture || V.bIsReflectionCapture ||
            V.bIsPlanarReflection || V.bIsVirtualTexture || V.CustomRenderPass ||
            V.StereoPass!=EStereoscopicPass::eSSP_FULL || V.UnscaledViewRect.Min!=FIntPoint::ZeroValue) return;
        const uint64 Request=ForestRequest.Load();
        bool LanternReadback=false;
#if WITH_EDITOR
        LanternReadback=FParse::Param(FCommandLine::Get(),TEXT("LanternLightingReadback"));
#endif
        bool StudioTransport=false;
#if WITH_EDITOR
        if(TerrainRawFrame==V.Family->FrameCounter&&TerrainRawScene==V.Family->Scene&&TerrainRawTarget==V.Family->RenderTarget)TerrainRawQueue.Observe(Graph,V);
        StudioTransport=MatchesTransport(*V.Family);
        if(StudioTransport&&CanonicalTransportFrame&&V.Family->ExposureSettings.bFixed&&
           FMath::IsNearlyEqual(V.Family->ExposureSettings.FixedEV100,WildwoodStudio::HanamiPreview02ReferenceEV(),.00001f)&&!V.Family->EngineShowFlags.VisualizeBuffer)
            WildwoodStudio::CanonicalTransport::Publish(V);
        else if(StudioTransport&&CanonicalTransportFrame&&!V.Family->EngineShowFlags.VisualizeBuffer&&
            (FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAutoEye"))||WildwoodStudio::HanamiPreview02EyePair())&&!V.Family->ExposureSettings.bFixed)
            WildwoodStudio::CanonicalTransport::Publish(V);
        if(StudioTransport&&(WildwoodStudio::HanamiPreview02SurveyScope()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiPrimaryDepth"))))HanamiDepthQueue.Observe(Graph,V);
        if(StudioTransport&&TransportReset){Meter.Observe(Graph,V,false);TransportReset=false;return;}
#endif
        if (Request || LanternReadback || StudioTransport) Meter.Observe(Graph,V,LanternReadback || StudioTransport || (Request>=V.Family->FrameCounter && Request<=V.Family->FrameCounter+4));
    }

    void PostRenderViewFamily_RenderThread(FRDGBuilder& Graph,FSceneViewFamily& Family) override
    {
        if (!Family.bIsMainViewFamily) return;
        FRasterSample Next;
        const FSceneView* View=Family.Views.Num()==1 ? Family.Views[0] : nullptr;
#if WITH_EDITOR
                if(View&&View->Family==&Family&&View->bIsViewInfo&&View->bIsGameView&&!View->bIsSceneCapture&&!View->bIsReflectionCapture&&MatchesTransport(Family)&&(FParse::Param(FCommandLine::Get(),TEXT("StudioMaterialMatched"))||FParse::Param(FCommandLine::Get(),TEXT("StudioGroundTransmissionWitness"))||
                    (FParse::Param(FCommandLine::Get(),TEXT("StudioFernTransmissionMotion"))&&FString(FCommandLine::Get()).Contains(TEXT("StudioFernMotionBuffer=")))||
                    (FParse::Param(FCommandLine::Get(),TEXT("StudioBermudaOpticalWitness"))&&FString(FCommandLine::Get()).Contains(TEXT("StudioBermudaAlphaArm="))))&&Family.FrameCounter%4==1){
                    const FVector Eye=View->ViewLocation,Aim=View->GetViewDirection();
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_MATERIAL_RENDER_FAMILY frame=%llu visual=%d buffer=%s fixed=%d ev=%.6f eye=%.4f,%.4f,%.4f aim=%.7f,%.7f,%.7f"),
                        Family.FrameCounter,int32(Family.EngineShowFlags.VisualizeBuffer),*View->CurrentBufferVisualizationMode.ToString(),int32(Family.ExposureSettings.bFixed),Family.ExposureSettings.FixedEV100,Eye.X,Eye.Y,Eye.Z,Aim.X,Aim.Y,Aim.Z);
                }
#endif
#if WITH_EDITOR
        if(View&&MatchesTransport(Family)&&View->bIsGameView&&!View->bIsSceneCapture&&!View->bIsReflectionCapture&&
           FParse::Param(FCommandLine::Get(),TEXT("StudioTemporal1600"))&&Family.FrameCounter%12==1){
            const auto Primary=UE::FXRenderingUtils::GetRawViewRectUnsafe(*View).Size();const auto Output=View->UnscaledViewRect.Size();
            const auto Target=Family.RenderTarget?Family.RenderTarget->GetSizeXY():FIntPoint::ZeroValue;
            const auto* Upscaler=Family.GetTemporalUpscalerInterface();const auto& P=View->FinalPostProcessSettings;const auto& Flags=Family.EngineShowFlags;
            const auto ReadCVar=[](const TCHAR* Key){const auto* V=IConsoleManager::Get().FindConsoleVariable(Key);return V?V->GetFloat():-1.f;};
            UE_LOG(LogTemp,Display,TEXT("STUDIO_TEMPORAL_RENDER frame=%llu primary=%d,%d output=%d,%d target=%d,%d secondary=%.6f aa=%d method=%d upscaler=%s history_pct=%.4f blur=%.6f blur_max=%.6f blur_show=%d blur_quality=%.0f dof_show=%d dof_quality=%.0f cut=%d gi=%d diffuse=%d direct=%d sky=%d fog=%d fixed=%d ev=%.6f hdr=%d hdr_target=%d format=%d gamut=%d"),
                Family.FrameCounter,Primary.X,Primary.Y,Output.X,Output.Y,Target.X,Target.Y,Family.SecondaryViewFraction,int32(View->AntiAliasingMethod),int32(View->PrimaryScreenPercentageMethod),
                Upscaler?Upscaler->GetDebugName():TEXT("none"),ReadCVar(TEXT("r.TSR.History.ScreenPercentage")),P.MotionBlurAmount,P.MotionBlurMax,int32(Flags.MotionBlur),ReadCVar(TEXT("r.MotionBlurQuality")),
                int32(Flags.DepthOfField),ReadCVar(TEXT("r.DepthOfFieldQuality")),int32(View->bCameraCut),int32(Flags.GlobalIllumination),int32(Flags.LumenGlobalIllumination),int32(Flags.DirectLighting),int32(Flags.SkyLighting),int32(Flags.Fog),
                int32(Family.ExposureSettings.bFixed),Family.ExposureSettings.FixedEV100,int32(Family.bIsHDR),Family.RenderTarget?int32(Family.RenderTarget->GetSceneHDREnabled()):-1,
                Family.RenderTarget?int32(Family.RenderTarget->GetDisplayOutputFormat()):-1,Family.RenderTarget?int32(Family.RenderTarget->GetDisplayColorGamut()):-1);
        }
#endif
        if (View && View->Family==&Family && Family.EngineShowFlags.Rendering &&
            !Family.EngineShowFlags.HitProxies && View->bIsViewInfo && View->bIsGameView &&
            !View->bIsSceneCapture && !View->bIsReflectionCapture && !View->bIsPlanarReflection &&
            !View->bIsVirtualTexture && !View->CustomRenderPass &&
            View->StereoPass==EStereoscopicPass::eSSP_FULL &&
            View->PrimaryScreenPercentageMethod!=EPrimaryScreenPercentageMethod::RawOutput &&
            View->UnscaledViewRect.Min==FIntPoint::ZeroValue)
        {
            if (const uint32 Values=Steps.Load(); Values && Family.RenderTarget && Family.bIsHDR)
                Reference(Graph,*Family.RenderTarget,Values);
            // Reuse the eye-adaptation history. No synchronous GPU readback.
            if (View->State) Next.Luminance=View->GetLastAverageSceneLuminance();
#if WITH_EDITOR
            // Same main Lit renderer state used by UE5.9 cached-lighting warning.
            // Log cumulative actual range each 24 frames and every violation;
            // no scene/lens adjustment or suppression. Cold and settled distinct.
            static bool CacheWasActive=false;static uint64 CacheFrames=0,CacheUnsafe=0;static float CacheMin=0.f,CacheMax=0.f;
            if(WildwoodStudio::HanamiCalibratedCacheExposureActive()&&View->State&&Family.EngineShowFlags.Lighting&&Family.EngineShowFlags.LumenGlobalIllumination){
                const auto* Data=IConsoleManager::Get().FindTConsoleVariableDataFloat(TEXT("r.EyeAdaptation.CachedLightingPreExposure"));
                const float CacheEV=Data?FMath::Clamp(Data->GetValueOnRenderThread(),-16.f,16.f):0.f;
                const float Pre=View->State->GetPreExposure();const bool Finite=FMath::IsFinite(Pre)&&Pre>0.f;
                const float ExposureEV=Finite?FMath::Log2(1.f/Pre):0.f;const float Low=CacheEV-12.f,High=CacheEV+8.f;
                const bool Safe=Data&&Finite&&FMath::IsNearlyEqual(CacheEV,8.f,.0001f)&&ExposureEV>=Low&&ExposureEV<=High;
                if(!CacheWasActive){CacheFrames=CacheUnsafe=0;CacheMin=CacheMax=ExposureEV;CacheWasActive=true;}
                ++CacheFrames;if(!Safe)++CacheUnsafe;CacheMin=FMath::Min(CacheMin,ExposureEV);CacheMax=FMath::Max(CacheMax,ExposureEV);
                if(CacheFrames==1||Family.FrameCounter%24==1||!Safe)UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_CACHED_LIGHTING_RENDER frame=%llu cvar_render_ev=%.6f pre=%.9g exposure_ev=%.6f safe_min=%.6f safe_max=%.6f safe=%d count=%llu unsafe_count=%llu observed_min=%.6f observed_max=%.6f actual_main_view=1 physical_cache_scale_only=1 release=0"),Family.FrameCounter,CacheEV,Pre,ExposureEV,Low,High,int32(Safe),CacheFrames,CacheUnsafe,CacheMin,CacheMax);
            }else CacheWasActive=false;
#endif

            Next.Forest=Meter.Get(*View);
#if WITH_EDITOR
            if(MatchesTransport(Family)&&View->State)
            {
                const auto& P=View->FinalPostProcessSettings;const auto& Flags=Family.EngineShowFlags;
                if(Family.FrameCounter%24==1)
                    UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_EYE frame=%llu fixed=%d fixed_ev=%.6f direct=%d gi=%d diffuse=%d sky=%d fog=%d method=%d bias=%.6f min=%.6f max=%.6f highlight=%.6f shadow=%.6f bloom=%.6f pre=%.9g previous_exposure=%.9g previous_luminance=%.9g"),
                        Family.FrameCounter,int32(Family.ExposureSettings.bFixed),Family.ExposureSettings.FixedEV100,int32(Flags.DirectLighting),int32(Flags.GlobalIllumination),
                        int32(Flags.LumenGlobalIllumination),int32(Flags.SkyLighting),int32(Flags.Fog),int32(P.AutoExposureMethod),P.AutoExposureBias,
                        P.AutoExposureMinBrightness,P.AutoExposureMaxBrightness,P.LocalExposureHighlightContrastScale,P.LocalExposureShadowContrastScale,P.BloomIntensity,
                        View->State->GetPreExposure(),View->GetLastEyeAdaptationExposure(),View->GetLastAverageSceneLuminance());
                const auto& S=Next.Forest;
                if(S.Frame&&S.Frame>=TransportStart&&S.Frame<=Family.FrameCounter&&Family.FrameCounter-S.Frame<=10)
                {
                    auto& A=Next.Transport;A.Epoch=TransportEpoch;A.EyeFrame=Family.FrameCounter;
                    A.Mask=uint32(Flags.DirectLighting)|(uint32(Flags.GlobalIllumination)<<1)|(uint32(Flags.LumenGlobalIllumination)<<2)|(uint32(Flags.SkyLighting)<<3)|(uint32(Flags.Fog)<<4);
                    A.Fixed=Family.ExposureSettings.bFixed;A.FixedEV=Family.ExposureSettings.FixedEV100;A.Pre=View->State->GetPreExposure();
                    A.PreviousExposure=View->GetLastEyeAdaptationExposure();A.PreviousLuminance=View->GetLastAverageSceneLuminance();A.Scene=S;
                    // The typed grouped EyePair is a separate manifest-admitted optical fixture.
                    // Populate the same actual renderer/lens fields for its frames; do not infer defaults.
                    if(WildwoodStudio::GIScreenTraceSequenceRequested()||FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiAutoEye"))||WildwoodStudio::HanamiPreview02EyePair())
                    {
                        const auto ReadInt=[](const TCHAR* K){const auto* C=IConsoleManager::Get().FindConsoleVariable(K);return C?C->GetInt():-1;};
                        A.GatherScreen=int32(P.LumenFinalGatherScreenTraces);A.ReflectionScreen=int32(P.LumenReflectionsScreenTraces);
                        A.GlobalGather=ReadInt(TEXT("r.Lumen.ScreenProbeGather.ScreenTraces"));A.ScreenShow=int32(Flags.LumenScreenTraces);
                        A.HardwareGI=ReadInt(TEXT("r.Lumen.HardwareRayTracing"));A.VSM=ReadInt(TEXT("r.Shadow.Virtual.Enable"));
                        A.LightingMode=ReadInt(TEXT("r.Lumen.HardwareRayTracing.LightingMode"));A.RayTracing=ReadInt(TEXT("r.RayTracing"));A.ISM=ReadInt(TEXT("r.RayTracing.Geometry.InstancedStaticMeshes"));
                        A.ExposureMethod=int32(P.AutoExposureMethod);A.Bias=P.AutoExposureBias;A.Min=P.AutoExposureMinBrightness;A.Max=P.AutoExposureMaxBrightness;
                        A.Highlight=P.LocalExposureHighlightContrastScale;A.Shadow=P.LocalExposureShadowContrastScale;A.Bloom=P.BloomIntensity;
                    }
                }
                if(S.Frame&&S.Frame>=TransportStart&&S.Frame>TransportLastSample&&S.Frame<=Family.FrameCounter&&Family.FrameCounter-S.Frame<=10)
                {
                    TransportLastSample=S.Frame;
                    if(S.Frame%24<3)UE_LOG(LogTemp,Display,TEXT("STUDIO_TRANSPORT_SCENE frame=%llu observed=%llu pre=%.9g eye=%.4f,%.4f,%.4f aim=%.7f,%.7f,%.7f p10=%.9g p50=%.9g p90=%.9g ground75=%.9g centre75=%.9g dark=%.6f open=%.6f lit=%.6f"),
                        S.Frame,Family.FrameCounter,S.Pre,S.Eye.X,S.Eye.Y,S.Eye.Z,S.Aim.X,S.Aim.Y,S.Aim.Z,S.Low,S.Mid,S.High,S.Ground,S.Centre,S.Dark,S.Open,S.Lit);
                }
            }
#endif
            Next.Frame=Family.FrameCounter;
            Next.Target=Family.RenderTarget;
            Next.Scene=Family.Scene;
            Next.Input=UE::FXRenderingUtils::GetRawViewRectUnsafe(*View).Size();
            Next.Output=View->UnscaledViewRect.Size();
        }
        // Never block the renderer for a hint. An invalid main family clears
        // the previous result. No view, graph or texture is retained.
        if (!Gate.TryLock()) return;
        Latest=Next;
        Gate.Unlock();
    }

    bool Read(FIntPoint& Primary,FIntPoint& Output,float* Light=nullptr,FForestReading* Forest=nullptr
#if WITH_EDITOR
              ,FStudioTransportSample* Transport=nullptr
#endif
              )
    {
        const auto* Client=LocalViewport();
        if (!Client || !Gate.TryLock()) return false;
        const FRasterSample Sample=Latest;
        Gate.Unlock();
        // Allow normal game/render thread latency. Avoid stale values across
        // travel, resize or a paused render stream with continuing game ticks.
        const uint64 Now=GFrameCounter;
        if (!Sample.Frame || Sample.Frame>Now || Now-Sample.Frame>4 ||
            Sample.Target!=static_cast<const FRenderTarget*>(Client->Viewport) ||
            Sample.Scene!=Client->GetWorld()->Scene || Sample.Output!=Client->Viewport->GetSizeXY() ||
            Sample.Input.X<=0 || Sample.Input.Y<=0 || Sample.Output.X<=0 || Sample.Output.Y<=0)
            return false;
        if (Light) *Light=Sample.Luminance;
        if (Forest && Sample.Forest.Frame && Sample.Forest.Frame<=Now && Now-Sample.Forest.Frame<=10)
            *Forest=Sample.Forest;
#if WITH_EDITOR
        if(Transport)*Transport=Sample.Transport;
#endif
        Primary=Sample.Input;
        Output=Sample.Output;
        return true;
    }
};

TSharedPtr<FDeviceRaster,ESPMode::ThreadSafe> DeviceRaster;
FDelegateHandle RasterStartup;

void RegisterDeviceRaster()
{
    if (!DeviceRaster && GEngine && GEngine->ViewExtensions)
        DeviceRaster=FSceneViewExtensions::NewExtension<FDeviceRaster>();
}
}

void SetSteps(int32 Peak,int32 White)
{
    check(IsInGameThread());
    Steps.Store(Peak>0 ? (uint32(Peak)<<16)|uint32(White) : 0u);
}

void StartRaster()
{
    check(IsInGameThread());
    if (DeviceRaster || RasterStartup.IsValid() || IsRunningCommandlet() || IsRunningDedicatedServer() ||
        !FApp::CanEverRender()) return;
    if (GEngine && GEngine->ViewExtensions) RegisterDeviceRaster();
    else RasterStartup=FCoreDelegates::GetOnPostEngineInit().AddStatic(&RegisterDeviceRaster);
}

void StopRaster()
{
    check(IsInGameThread());
    if (RasterStartup.IsValid())
    {
        FCoreDelegates::GetOnPostEngineInit().Remove(RasterStartup);
        RasterStartup.Reset();
    }
    // In-flight families hold their own shared references.
    DeviceRaster.Reset();
}

FForestReading SampleForest()
{
    check(IsInGameThread());
    ForestRequest.Store(GFrameCounter);
    FIntPoint Primary,Output;
    FForestReading Result;
    if (DeviceRaster) DeviceRaster->Read(Primary,Output,nullptr,&Result);
    return Result;
}

#if WITH_EDITOR
bool ReadStudioTransport(uint32 ExpectedEpoch,FStudioTransportSample& Out)
{
    check(IsInGameThread());Out={};FIntPoint P,O;
    return ExpectedEpoch&&DeviceRaster&&DeviceRaster->Read(P,O,nullptr,nullptr,&Out)&&Out.Epoch==ExpectedEpoch&&Out.Scene.Frame&&Out.EyeFrame>=Out.Scene.Frame;
}
#endif
float LastLuminance()
{
    check(IsInGameThread());
    FIntPoint Primary,Output;
    float Light=-1.f;
    return DeviceRaster && DeviceRaster->Read(Primary,Output,&Light) ? Light : -1.f;
}

bool LastRaster(FIntPoint& Primary,FIntPoint& Output)
{
    check(IsInGameThread());
    Primary=Output=FIntPoint::ZeroValue;
    return DeviceRaster && DeviceRaster->Read(Primary,Output);
}
}
#endif
