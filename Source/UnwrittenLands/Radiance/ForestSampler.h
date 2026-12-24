#pragma once

#include "ForestReading.h"
#include "Containers/StridedView.h"
#include "Math/Float16Color.h"
#include "RHIGPUReadback.h"
#include "SceneManagement.h"
#include "SceneTexturesConfig.h"
#include "ScreenPass.h"
#if WITH_EDITOR
#include "RenderUtils.h"
#include "HAL/IConsoleManager.h"
#include "RHI.h"
#endif

namespace Radiance
{
// One small point-sampled grid. Do not use the post-tonemap image or
// normalize with the current frame's exposure when an older grid arrives.
class FForestSampler
{
    static constexpr int32 W=64,H=36;
    struct FSlot
    {
        FRHIGPUTextureReadback Read{TEXT("ForestReading")};
        FForestReading Data;
        uint32 Serial=0;
    };
    FSlot Slots[2];
    uint32 Serial=0,Key=0;
    uint64 Last=0;
    const FSceneInterface* Scene=nullptr;
    const FRenderTarget* Target=nullptr;
    FIntPoint Size=FIntPoint::ZeroValue,Input=FIntPoint::ZeroValue;
    FForestReading Latest;

    // Log bins keep the cost bounded on the render thread. Fractional bin
    // interpolation avoids quantizing the exposure into quarter stops.
    struct FDistribution
    {
        int32 Count[112]={},Total=0;
        void Add(int32 Bin) { ++Count[Bin]; ++Total; }
        float At(float P) const
        {
            float N=P*Total;
            for (int32 I=0;I<112;++I)
            {
                if (N<Count[I]) return FMath::Exp2(-22.f+.25f*(I+N/Count[I]));
                N-=Count[I];
            }
            return 64.f;
        }
    };
    static bool Measure(FSlot& Slot)
    {
        int32 Pitch=0,Rows=0;
        const auto* Pixels=static_cast<const FFloat16Color*>(Slot.Read.Lock(Pitch,&Rows));
        if (!Pixels) return false;
        auto& R=Slot.Data;
        const float Scale=1.f/R.Pre;
        FDistribution All,Path,Middle;
#if WITH_EDITOR
        FDistribution Bark,Grass,Top;
        FVector3d LeftRGB=FVector3d::ZeroVector,RightRGB=FVector3d::ZeroVector;
        int32 LeftCount=0,RightCount=0;
#endif
        if (Pitch>=W && Rows>=H)
        for (int32 Y=0;Y<H;++Y)
        for (int32 X=0;X<W;++X)
        {
            const auto& C=Pixels[Y*Pitch+X];
            const float L=(.2126f*float(C.R)+.7152f*float(C.G)+.0722f*float(C.B))*Scale;
            if (!FMath::IsFinite(L)) continue;
            const int32 B=FMath::Clamp(FMath::FloorToInt(4.f*(22.f+FMath::Log2(FMath::Max(1.e-7f,L)))),0,111);
            All.Add(B);
#if WITH_EDITOR
            // Review regions only, never part of the exposure response.
            if (X>=15 && X<21 && Y>=2 && Y<20) Bark.Add(B);
            if (X>=41 && X<59 && Y>=19 && Y<32) Grass.Add(B);
            if (X>=45 && X<63 && Y>=2 && Y<14) Top.Add(B);
            // Fixed lower-side scene patches avoid the central character;
            // diagnostic only, divide RGB by the pre-exposure of this exact frame.
            if(Y>=22 && Y<32){
                const FVector3d RGB(double(float(C.R))*Scale,double(float(C.G))*Scale,double(float(C.B))*Scale);
                if(X>=10 && X<26){LeftRGB+=RGB;++LeftCount;}
                if(X>=38 && X<54){RightRGB+=RGB;++RightCount;}
            }
#endif
            if (X>=12 && X<52 && Y>=21 && Y<33) Path.Add(B);
            if (X>=16 && X<48 && Y>=9 && Y<27) Middle.Add(B);
            R.Dark+=1.f-FMath::SmoothStep(.00005f,.00020f,L);
            R.Open+=FMath::SmoothStep(.003f,.012f,L);
            R.Lit+=FMath::SmoothStep(.025f,.1f,L);
        }
        Slot.Read.Unlock();
        if (All.Total!=W*H) return false;
#if WITH_EDITOR
        if (FParse::Param(FCommandLine::Get(),TEXT("LanternLightingReadback")) && R.Frame%24<3 && LeftCount==160 && RightCount==160)
        {
            LeftRGB/=double(LeftCount);RightRGB/=double(RightCount);
            UE_LOG(LogTemp,Display,TEXT("LANTERN_SCENE_LINEAR frame=%llu pre=%.8g eye=%.3f,%.3f,%.3f aim=%.5f,%.5f,%.5f left=%.8g,%.8g,%.8g right=%.8g,%.8g,%.8g"),R.Frame,R.Pre,R.Eye.X,R.Eye.Y,R.Eye.Z,R.Aim.X,R.Aim.Y,R.Aim.Z,LeftRGB.X,LeftRGB.Y,LeftRGB.Z,RightRGB.X,RightRGB.Y,RightRGB.Z);
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("HeightStudy")))
            UE_LOG(LogTemp,Display,TEXT("WOOD_SAMPLE source=%llu pre=%.8g trunk50=%.8g trunk90=%.8g grass50=%.8g grass90=%.8g gap90=%.8g"),
                R.Frame,R.Pre,Bark.At(.50f),Bark.At(.90f),Grass.At(.50f),Grass.At(.90f),Top.At(.90f));
#endif
        R.Low=All.At(.1f); R.Mid=All.At(.5f); R.High=All.At(.9f);
        R.Ground=Path.At(.75f); R.Centre=Middle.At(.75f);
        R.Dark/=All.Total; R.Open/=All.Total; R.Lit/=All.Total;
        return true;
    }

public:
    void Observe(FRDGBuilder& Graph,const FSceneView& V,bool Requested)
    {
        const auto& F=*V.Family;
        const auto Frame=F.FrameCounter;
#if WITH_EDITOR
        if (Requested && FParse::Param(FCommandLine::Get(),TEXT("LanternSurfaceDiagnostic")) && Frame%24==0)
        {
            // Per-view override can force Surface Cache even if the console
            // says mode 1. Require the actual default/hit-lit view and supported
            // RayGen dispatch rather than mistaking a saved CVar for operation.
            const auto* Mode=IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("r.Lumen.HardwareRayTracing.LightingMode"));
            UE_LOG(LogTemp,Display,TEXT("LANTERN_RT_SURFACE_VIEW frame=%llu mode=%d override=%d raygen=%d gi=%d"),Frame,
                Mode?Mode->GetValueOnRenderThread():-1,int(V.FinalPostProcessSettings.LumenRayLightingMode),
                int(CanUseRayTracingShaders(V.GetShaderPlatform()) && GRHISupportsRayTracingDispatchIndirect),
                int(V.FinalPostProcessSettings.DynamicGlobalIlluminationMethod));
        }
#endif
#if WITH_EDITOR
        if(Requested && FParse::Param(FCommandLine::Get(),TEXT("LanternCacheVisualiser")) && Frame%24==0)
        {
            const auto Read=[](const TCHAR* Key){const auto* C=IConsoleManager::Get().FindConsoleVariable(Key);return C?C->GetInt():-1;};
            UE_LOG(LogTemp,Display,TEXT("LANTERN_CACHE_VIEW frame=%llu visualizer=%d hw=%d hit=%d viz_hit=%d override=%d gi=%d fog=%d volume=%d"),
                Frame,Read(TEXT("r.Lumen.Visualize")),Read(TEXT("r.Lumen.HardwareRayTracing")),Read(TEXT("r.Lumen.HardwareRayTracing.LightingMode")),
                Read(TEXT("r.Lumen.Visualize.HardwareRayTracing.HitLighting")),int(V.FinalPostProcessSettings.LumenRayLightingMode),
                int(V.FinalPostProcessSettings.DynamicGlobalIlluminationMethod),Read(TEXT("r.Fog")),Read(TEXT("r.VolumetricFog")));
            if(FParse::Param(FCommandLine::Get(),TEXT("LanternTransportLockedExposure")) && V.State)
                UE_LOG(LogTemp,Display,TEXT("LANTERN_CACHE_EXPOSURE frame=%llu visualizer=%d fog=%d quality=%d pre=%.8g last_exposure=%.8g adaptive_shadow=%d show_eye=%d bias=%.8g physical=%d aperture=%.8g shutter=%.8g iso=%.8g"),
                    Frame,Read(TEXT("r.Lumen.Visualize")),Read(TEXT("r.Fog")),Read(TEXT("r.EyeAdaptationQuality")),V.State->GetPreExposure(),V.GetLastEyeAdaptationExposure(),Read(TEXT("r.LumenScene.DirectLighting.HardwareRayTracing.AdaptiveShadowTracing")),int32(F.EngineShowFlags.EyeAdaptation),V.FinalPostProcessSettings.AutoExposureBias,
                    int32(V.FinalPostProcessSettings.AutoExposureApplyPhysicalCameraExposure),V.FinalPostProcessSettings.DepthOfFieldFstop,V.FinalPostProcessSettings.CameraShutterSpeed,V.FinalPostProcessSettings.CameraISO);
        }
#endif
        const auto Rect=UE::FXRenderingUtils::GetRawViewRectUnsafe(V);
        if (!Requested || V.bCameraCut || !V.State || Key!=V.GetViewKey() ||
            Scene!=F.Scene || Target!=F.RenderTarget || Size!=V.UnscaledViewRect.Size() ||
            Input!=Rect.Size() || Frame>Last+12)
        {
            ++Serial;
            Latest={};
            Scene=F.Scene; Target=F.RenderTarget; Size=V.UnscaledViewRect.Size();
            Input=Rect.Size(); Key=V.GetViewKey();
            Last=0;
        }
        FSlot* Free=nullptr;
        for (auto& Slot:Slots)
        {
            if (Slot.Data.Frame && Slot.Data.Frame<Frame && Slot.Read.IsReady())
            {
                if (Slot.Serial==Serial && Slot.Data.Frame>Latest.Frame && Measure(Slot))
                    Latest=Slot.Data;
                Slot.Data={};
            }
            if (!Slot.Data.Frame) Free=&Slot;
        }
        if (!Requested || !Free || !Key || !V.State || Frame<Last+3 || Rect.Min!=FIntPoint::ZeroValue ||
            Rect.Width()<W || Rect.Height()<H || V.GetFeatureLevel()<ERHIFeatureLevel::SM5) return;
        const float Pre=V.State->GetPreExposure();
        if (!(Pre>0.f && FMath::IsFinite(Pre))) return;
        const auto* Textures=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
            Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::SceneColor);
        FRDGTextureRef Color=Textures ? (*Textures)->SceneColorTexture : nullptr;
        if (!Color || !Color->HasBeenProduced() || Color->Desc.NumSamples!=1 ||
            Color->Desc.Dimension!=ETextureDimension::Texture2D || Color->Desc.Extent.X<Rect.Max.X ||
            Color->Desc.Extent.Y<Rect.Max.Y || Color->Desc.Format!=PF_FloatRGBA) return;
        RDG_EVENT_SCOPE(Graph,"ForestMeter");
        const auto Desc=FRDGTextureDesc::Create2D(FIntPoint(W,H),PF_FloatRGBA,
            FClearValueBinding::None,TexCreate_ShaderResource|TexCreate_RenderTargetable);
        auto* Grid=Graph.CreateTexture(Desc,TEXT("Radiance.ForestMeter"));
        AddDrawTexturePass(Graph,FScreenPassViewInfo(V),FScreenPassTexture(Color,Rect),
            FScreenPassRenderTarget(Grid,ERenderTargetLoadAction::ENoAction));
        AddEnqueueCopyPass(Graph,&Free->Read,Grid);
        Last=Frame;
        Free->Serial=Serial;
        Free->Data.Frame=Frame; Free->Data.Pre=Pre;
        Free->Data.Eye=V.ViewLocation; Free->Data.Aim=V.ViewRotation.Vector();
    }

    FForestReading Get(const FSceneView& V) const
    {
        return V.GetViewKey()==Key && V.Family->Scene==Scene && V.Family->RenderTarget==Target &&
            V.UnscaledViewRect.Size()==Size ? Latest : FForestReading{};
    }
};
}
