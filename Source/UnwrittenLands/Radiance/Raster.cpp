#include "Raster.h"

#if UE_BUILD_DEVELOPMENT
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FXRenderingUtils.h"
#include "HAL/CriticalSection.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SceneViewExtensionContext.h"
#include "UnrealClient.h"

namespace Radiance
{
namespace
{
struct FRasterSample
{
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

public:
    explicit FDeviceRaster(const FAutoRegister& Key) : FSceneViewExtensionBase(Key) {}

    bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
    {
        if (!IsInGameThread() || !Context.Viewport) return false;
        const auto* Client=LocalViewport();
        return Client && Client->Viewport==Context.Viewport;
    }

    void PostRenderViewFamily_RenderThread(FRDGBuilder&,FSceneViewFamily& Family) override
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

    bool Read(FIntPoint& Primary,FIntPoint& Output)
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

bool LastRaster(FIntPoint& Primary,FIntPoint& Output)
{
    check(IsInGameThread());
    Primary=Output=FIntPoint::ZeroValue;
    return DeviceRaster && DeviceRaster->Read(Primary,Output);
}
}
#endif
