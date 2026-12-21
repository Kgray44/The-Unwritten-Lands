#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Readback.h"
#include "GameTime.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace Radiance
{
// Existing observation and queue only. Coordinates are stationary window
// probes, never an assertion of material or coverage at those pixels.
inline void CrystalFrame(FReadQueue& Reads,FRDGBuilder& Graph,const FSceneView& V,const FIntRect& Rect)
{
    static const int32 Rate=[]()
    {
        const auto* Args=FCommandLine::Get();
        int32 FPS=0;
        if (FParse::Param(Args,TEXT("RadianceCrystal")) && FParse::Param(Args,TEXT("RadianceField")) &&
            FParse::Param(Args,TEXT("RadianceClarity")) && FParse::Param(Args,TEXT("BookRoute")) &&
            FParse::Param(Args,TEXT("unattended")) && FParse::Param(Args,TEXT("RenderOffscreen")) &&
            FParse::Value(Args,TEXT("-fps="),FPS) && (FPS==24 || FPS==60)) return FPS;
        return int32(0);
    }();
    if (!Rate || !V.GetViewKey() || V.GetFeatureLevel()<ERHIFeatureLevel::SM5 ||
        !V.ViewMatrices.IsPerspectiveProjection() || V.StereoPass!=EStereoscopicPass::eSSP_FULL) return;
    const uint64 F=V.Family->FrameCounter;
    static const bool Crossing=Rate==24 && FParse::Param(FCommandLine::Get(),TEXT("LivingCanopyWalk"));
    if (F<760 || F>uint64(Crossing ? 4320 : Rate==24 ? 1510 : 1810)) return;
    const auto Read=[](const TCHAR* Name)
    {
        const auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
        return C ? C->GetFloat() : -1.f;
    };
    const auto& T=V.Family->Time;
    const auto& P=V.ViewLocation;
    const auto& A=V.ViewRotation;
    UE_LOG(LogTemp,Display,TEXT("RAD_CRYSTAL f=%llu key=%u sim=%.9f dt=%.9f eye=%.4f,%.4f,%.4f aim=%.5f,%.5f,%.5f clamp=%.3f speed=%.3f flicker=%.0f resurrect=%.0f thin=%.0f quality=%.0f fog=%.0f weight=%.5f dyn=%.0f"),
        F,V.GetViewKey(),T.GetWorldTimeSeconds(),T.GetDeltaWorldTimeSeconds(),P.X,P.Y,P.Z,A.Pitch,A.Yaw,A.Roll,
        Read(TEXT("r.TSR.Velocity.WeightClampingSampleCount")),Read(TEXT("r.TSR.Velocity.WeightClampingPixelSpeed")),
        Read(TEXT("r.TSR.ShadingRejection.Flickering")),Read(TEXT("r.TSR.Resurrection")),
        Read(TEXT("r.TSR.ThinGeometryDetection")),Read(TEXT("r.TSR.History.UpdateQuality")),
        Read(TEXT("r.VolumetricFog.TemporalReprojection")),Read(TEXT("r.VolumetricFog.HistoryWeight")),
        Read(TEXT("r.DynamicRes.OperationMode")));
    static const bool Timed=Crossing && FParse::Param(FCommandLine::Get(),TEXT("CanopyPace"));
    if (Timed || (Crossing && F>1510)) return;
    const bool Walk=Rate==24 ? F>=1070 && F<=1115 : F>=1250 && F<=1355;
    const bool Stop=Rate==24 ? F>=1194 && F<=1259 : F>=1559 && F<=1721;
    if (!Walk && !Stop) return;
    const auto* Textures=UE::FXRenderingUtils::GetOrCreateSceneTextureUniformBuffer(
        Graph,MakeStridedView(sizeof(FSceneView),&V,1),V.GetFeatureLevel(),ESceneTextureSetupMode::SceneDepth);
    FRDGTextureRef Depth=Textures ? (*Textures)->SceneDepthTexture : nullptr;
    FRDGTextureRef Motion=UE::FXRenderingUtils::GetSceneVelocityTexture(V);
    const auto Probe=[&](const TCHAR* Tag,int32 X,int32 Y)
    {
        const auto J=V.ViewMatrices.GetTemporalAAJitter();
        const FIntPoint Pixel=Rect.Min+FIntPoint(
            FMath::FloorToInt(((X+.5)/1600.+J.X*.5)*Rect.Width()),
            FMath::FloorToInt(((Y+.5)/900.-J.Y*.5)*Rect.Height()));
        UE_LOG(LogTemp,Display,TEXT("RAD_SITE f=%llu key=%u tag=%s pre=%d,%d ref=%d,%d"),
            F,V.GetViewKey(),Tag,Pixel.X,Pixel.Y,X,Y);
        Reads.Queue(Graph,V,Rect,FName(Tag),Pixel,Motion,Depth);
    };
    Probe(TEXT("Grass"),Walk ? 571 : 1132,Walk ? 732 : 751);
    Probe(TEXT("Bough"),Walk ? 502 : 602,Walk ? 285 : 178);
    Probe(TEXT("Opening"),Walk ? 745 : 499,Walk ? 345 : 428);
}
}
#endif
