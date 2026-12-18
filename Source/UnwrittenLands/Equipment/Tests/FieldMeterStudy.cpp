// Editor-only exposure diagnostics. No render commands, readbacks, view edits
// or selection of settings. The last available histogram may lag the camera.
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
public:
    FFieldLightProbe(const FAutoRegister& Key,UWorld* WorldIn)
        : FWorldSceneViewExtension(Key,WorldIn) {}

    void Stop() { Enabled.store(false); }

    virtual bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext& Context) const override
    {
        if (!Enabled.load() || !IsInGameThread() || !Context.Viewport || !GetWorld() ||
            !FWorldSceneViewExtension::IsActiveThisFrame_Internal(Context)) return false;
        const auto* Client=GetWorld()->GetGameViewport();
        return Client && Context.Viewport==Client->Viewport && Context.Viewport->GetClient()==Client;
    }

    virtual void PreRenderView_RenderThread(FRDGBuilder&,FSceneView& View) override
    {
        // Same main-view filtering as Observatory. No UObject access here.
        if (!Enabled.load() || !View.Family || !View.Family->bIsMainViewFamily || !View.bIsGameView || !View.bIsViewInfo ||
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
    if (LightProbe) LightProbe->Stop();
    LightProbe.Reset();
}

void UFieldCamera::StartLightProbe()
{
    StopLightProbe();
    if (!FParse::Param(FCommandLine::Get(),TEXT("FieldMeterStudy")) || !FApp::IsUnattended() ||
        GetWorld()->WorldType!=EWorldType::PIE || GetNetMode()!=NM_Standalone) return;
    if (auto* Client=GetWorld()->GetGameViewport(); Client && Client->Viewport)
        LightProbe=FSceneViewExtensions::NewExtension<FFieldLightProbe>(GetWorld());
}
#endif
