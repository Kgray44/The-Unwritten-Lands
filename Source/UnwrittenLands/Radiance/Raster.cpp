#include "Raster.h"

#if UE_BUILD_DEVELOPMENT
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FXRenderingUtils.h"
#include "HAL/CriticalSection.h"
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
#include "ForestSampler.h"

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

public:
    explicit FDeviceRaster(const FAutoRegister& Key) : FSceneViewExtensionBase(Key) {}

    bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
    {
        if (!IsInGameThread() || !Context.Viewport) return false;
        const auto* Client=LocalViewport();
        return Client && Client->Viewport==Context.Viewport;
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
        if (Request || LanternReadback) Meter.Observe(Graph,V,LanternReadback || (Request>=V.Family->FrameCounter && Request<=V.Family->FrameCounter+4));
    }

    void PostRenderViewFamily_RenderThread(FRDGBuilder& Graph,FSceneViewFamily& Family) override
    {
        if (!Family.bIsMainViewFamily) return;
        FRasterSample Next;
        const FSceneView* View=Family.Views.Num()==1 ? Family.Views[0] : nullptr;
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
            Next.Forest=Meter.Get(*View);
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

    bool Read(FIntPoint& Primary,FIntPoint& Output,float* Light=nullptr,FForestReading* Forest=nullptr)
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
