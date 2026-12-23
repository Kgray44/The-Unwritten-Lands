// Editor-only confirmation and diagnostics. No render commands, readbacks,
// view edits or selection of settings. The last histogram may lag the camera.
#if WITH_EDITOR
#include "../FieldCamera.h"
#include "../FieldMeter.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "SceneViewExtensionContext.h"
#include "UnrealClient.h"

class FFieldLightProbe final : public FWorldSceneViewExtension
{
    std::atomic<bool> Enabled{true};
    int32 RenderCount=0;
    const bool Study;
    TWeakObjectPtr<UFieldCamera> Owner;
public:
    FFieldLightProbe(const FAutoRegister& Key,UWorld* WorldIn,UFieldCamera* InOwner,bool InStudy)
        : FWorldSceneViewExtension(Key,WorldIn), Study(InStudy), Owner(InOwner) {}

    void Stop() { Enabled.store(false); }

    virtual bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
    {
        if (!Enabled.load() || !IsInGameThread() || !Context.Viewport || !GetWorld() ||
            !FWorldSceneViewExtension::IsActiveThisFrame_Internal(Context)) return false;
        const auto* Client=GetWorld()->GetGameViewport();
        return Client && Context.Viewport==Client->Viewport && Context.Viewport->GetClient()==Client;
    }

    // ULocalPlayer has blended volumes, camera and cached overrides.
    // Confirm this very frame before allowing a manual exposure receipt.
    virtual void SetupView(FSceneViewFamily& Family,FSceneView& View) override
    {
        // bIsMainViewFamily is set later, when GameViewportClient submits
        // the scene. At SetupView identify the actual game viewport instead.
        if (!Enabled.load() || !IsInGameThread() || !GetWorld()) return;
        const auto* Client=GetWorld()->GetGameViewport();
        if (!Client || !Client->Viewport || Family.RenderTarget!=Client->Viewport ||
            Family.Views.Num()!=1 || Family.Views[0]!=&View || !View.bIsGameView ||
            !Family.EngineShowFlags.Rendering || !Family.EngineShowFlags.PostProcessing ||
            !Family.EngineShowFlags.EyeAdaptation || Family.EngineShowFlags.HitProxies ||
            View.bIsSceneCapture || View.bIsReflectionCapture || View.bIsPlanarReflection ||
            View.StereoPass!=EStereoscopicPass::eSSP_FULL) return;
        auto* Kit=Owner.Get();
        if (!Kit || Kit->LightProbe.Get()!=this) return;
        const auto& S=View.FinalPostProcessSettings;
        // The ticket stays live until the PNG worker completes. Only the
        // actual shutter frame represents the settings in that photograph.
        const bool Exposing=Kit->PendingId && Kit->ShutterFrame==GFrameCounter;
        if (!Kit->ManualExposure)
        {
            Kit->ConfirmedLightFrame=S.AutoExposureMethod!=AEM_Manual ? GFrameCounter : MAX_uint64;
            if (Exposing && FParse::Param(FCommandLine::Get(),TEXT("FieldManualLight")) &&
                FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
                UE_LOG(LogTemp,Display,TEXT("FIELD_AUTO_LIGHT restored=%d bias=%.3f"),
                    int(S.AutoExposureMethod!=AEM_Manual),S.AutoExposureBias);
            return;
        }
        const bool Applied=S.AutoExposureMethod==AEM_Manual && S.AutoExposureApplyPhysicalCameraExposure &&
            S.CameraISO==float(Kit->LightDials.ISO) && S.CameraShutterSpeed==float(Kit->LightDials.Hz) &&
            FMath::IsNearlyEqual(S.DepthOfFieldFstop,float(Kit->Lens.FStop),.0001f) &&
            FMath::IsNearlyEqual(S.AutoExposureBias,float(Kit->Lens.Bias),.0001f) && !S.AutoExposureBiasCurve;
        Kit->ConfirmedLightFrame=Applied ? GFrameCounter : MAX_uint64;
        if (Exposing && FParse::Param(FCommandLine::Get(),TEXT("FieldEvidence")))
            UE_LOG(LogTemp,Display,TEXT("FIELD_FINAL_LIGHT applied=%d iris=%.5f hz=%.0f iso=%.0f bias=%.3f"),
                int(Applied),S.DepthOfFieldFstop,S.CameraShutterSpeed,S.CameraISO,S.AutoExposureBias);
    }

    virtual void PreRenderView_RenderThread(FRDGBuilder&,FSceneView& View) override
    {
        // Same main-view filtering as Observatory. No UObject access here.
        if (!Study || !Enabled.load() || !View.Family || !View.Family->bIsMainViewFamily || !View.bIsGameView || !View.bIsViewInfo ||
            !View.Family->EngineShowFlags.Rendering || View.Family->EngineShowFlags.HitProxies ||
            View.bIsVirtualTexture || View.CustomRenderPass || View.StereoPass!=EStereoscopicPass::eSSP_FULL ||
            View.Family->Views.Num()!=1 || View.Family->Views[0]!=&View || View.bIsSceneCapture || View.bIsReflectionCapture ||
            View.bIsPlanarReflection || !View.IsPrimarySceneView() || RenderCount>=12000) return;
        if (++RenderCount%12) return;
        const auto& Settings=View.FinalPostProcessSettings;
        const float Average=View.GetLastAverageSceneLuminance();
        const float Exposure=View.GetLastEyeAdaptationExposure();
        static const auto* Extended=IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange"));
        static const auto* Lens=IConsoleManager::Get().FindTConsoleVariableDataFloat(TEXT("r.EyeAdaptation.LensAttenuation"));
        const double Q=Lens ? Lens->GetValueOnRenderThread() : 0.;
        if (!Extended || !Lens || !(Q>0.) || !FMath::IsFinite(Q) ||
            !(Average>0.f) || !FMath::IsFinite(Average) || !(Exposure>0.f) || !FMath::IsFinite(Exposure) ||
            Settings.AutoExposureMethod==AEM_Manual || View.bCameraCut)
        {
            UE_LOG(LogTemp,Display,TEXT("FIELD_METER unavailable frame=%u method=%d"),
                View.Family->FrameNumber,int(Settings.AutoExposureMethod));
            return;
        }
        const double MaxLuminance=Extended->GetValueOnRenderThread() ? .78/FMath::Max(Q,.01) : 1.;
        const double Reference=FMath::Log2(Average/(.18*MaxLuminance));
        UE_LOG(LogTemp,Display,TEXT("FIELD_METER frame=%u method=%d average=%.9f exposure=%.9f max=%.9f reference=%.6f"),
            View.Family->FrameNumber,int(Settings.AutoExposureMethod),Average,Exposure,MaxLuminance,Reference);
        // Compare four solver proposals, all for the same virtual 50 mm lens,
        // base f/4, 1/125 s and ISO 400. These are never active settings.
        using Mode=FieldKit::ExposureMode;
        for (Mode Choice : {Mode::AperturePriority,Mode::ShutterPriority,Mode::Program,Mode::Auto})
        {
            const auto P=FieldKit::Meter(Choice,{4.,1./125.,400.},Reference,0.,50.);
            if (P) UE_LOG(LogTemp,Display,TEXT("FIELD_PROPOSAL frame=%u mode=%d iris=%.8f seconds=%.10f iso=%.6f residual=%.6f"),
                View.Family->FrameNumber,int(Choice),P->Setting.FStop,P->Setting.Seconds,P->Setting.ISO,P->Residual);
        }
    }
};

void UFieldCamera::StopLightProbe()
{
    // In-flight view families retain shared references after release.
    ConfirmedLightFrame=MAX_uint64;
    if (LightProbe) LightProbe->Stop();
    LightProbe.Reset();
}

void UFieldCamera::StartLightProbe()
{
    StopLightProbe();
    if (GetWorld()->WorldType!=EWorldType::PIE || GetNetMode()!=NM_Standalone) return;
    const bool StudyMeter=FApp::IsUnattended() && FParse::Param(FCommandLine::Get(),TEXT("FieldMeterStudy"));
    if (!StudyMeter && !FParse::Param(FCommandLine::Get(),TEXT("FieldManualLight"))) return;
    if (auto* Client=GetWorld()->GetGameViewport(); Client && Client->Viewport)
        LightProbe=FSceneViewExtensions::NewExtension<FFieldLightProbe>(GetWorld(),this,StudyMeter);
}
#endif
