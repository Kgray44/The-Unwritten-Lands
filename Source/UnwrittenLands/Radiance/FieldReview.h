#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "../Horizon.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "SceneView.h"

namespace Radiance
{
// Observations of standard map actors on the game thread. No world, component
// or CVar is retained or edited. The renderer may still skip a configured pass.
inline bool FieldEnabled(UWorld* World, const FSceneViewFamily& Family)
{
    static const bool Enabled = []()
    {
        const TCHAR* Args = FCommandLine::Get();
        FString Directory;
        return FParse::Param(Args,TEXT("RadianceField")) && FParse::Param(Args,TEXT("RadianceReview")) &&
            FParse::Param(Args,TEXT("game")) && FParse::Param(Args,TEXT("WaymarkTest")) &&
            FParse::Param(Args,TEXT("RenderOffscreen")) && FParse::Param(Args,TEXT("unattended")) &&
            !IsRunningCommandlet() && FApp::IsUnattended() && FParse::Param(Args,TEXT("SaveToUserDir")) &&
            !FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_ROOT")).IsEmpty() &&
            FParse::Value(Args,TEXT("-UserDir="),Directory) && !Directory.IsEmpty() && !FPaths::IsRelative(Directory) &&
            FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),Directory);
    }();
    return Enabled && World && World->WorldType == EWorldType::Game &&
        World->GetNetMode() == NM_Standalone && Family.Scene == World->Scene;
}

inline bool CaptureLight(uint64 Frame)
{
    static const FIntPoint Range = []()
    {
        int32 Start=0, Count=0;
        const TCHAR* Args = FCommandLine::Get();
        if (!FParse::Value(Args,TEXT("-RadianceLightStart="),Start) ||
            !FParse::Value(Args,TEXT("-RadianceLightCount="),Count) ||
            Start < 1 || Count < 1 || Count > 512) return FIntPoint::ZeroValue;
        return FIntPoint(Start,Count);
    }();
    return Frame >= uint64(Range.X) && Frame-uint64(Range.X) < uint64(Range.Y);
}

inline void ReviewField(UWorld* World, const FSceneViewFamily& Family)
{
    const uint64 Frame = Family.FrameCounter;
    if (!Frame || Frame % 24 != 1) return;

    const auto Setting = [](const TCHAR* Name)
    {
        const IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(Name);
        return Var ? Var->GetFloat() : -1.f;
    };
    const auto Shown = [](const USceneComponent* Component)
    {
        return Component->IsRegistered() && Component->IsVisible() && !Component->bHiddenInGame &&
            Component->GetOwner() && !Component->GetOwner()->IsHidden();
    };
    int32 Fogs=0, Suns=0, Clouds=0, Skies=0;
    for (TActorIterator<ASkyAtmosphere> It(World); It; ++It)
    {
        const auto* Sky=It->FindComponentByClass<USkyAtmosphereComponent>();
        if (Sky && Shown(Sky)) ++Skies;
    }
    UE_LOG(LogTemp,Display,TEXT("RAD_SKY f=%llu skies=%d showSky=%d showCloud=%d sky=%.0f fog=%.0f effects=%.0f shadows=%.0f post=%.0f vsm=%.0f"),
        Frame,Skies,int32(Family.EngineShowFlags.Atmosphere),int32(Family.EngineShowFlags.Cloud),
        Setting(TEXT("r.SkyAtmosphere")),Setting(TEXT("r.Fog")),Setting(TEXT("sg.EffectsQuality")),
        Setting(TEXT("sg.ShadowQuality")),Setting(TEXT("sg.PostProcessQuality")),Setting(TEXT("r.Shadow.Virtual.Enable")));
    for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
    {
        const auto* Fog = It->FindComponentByClass<UExponentialHeightFogComponent>();
        if (!Fog || !Shown(Fog)) continue;
        ++Fogs;
        UE_LOG(LogTemp, Display, TEXT("RAD_FOG f=%llu id=%u enabled=%d density=%.7f falloff=%.5f startCm=%.2f volumeStartCm=%.2f distanceCm=%.2f extinction=%.5f phase=%.5f"),
            Frame,Fog->GetUniqueID(),int32(Fog->bEnableVolumetricFog),Fog->FogDensity,Fog->FogHeightFalloff,
            Fog->StartDistance,Fog->VolumetricFogStartDistance,Fog->VolumetricFogDistance,
            Fog->VolumetricFogExtinctionScale,Fog->VolumetricFogScatteringDistribution);
        const auto& Extra=Fog->SecondFogData;
        UE_LOG(LogTemp,Display,TEXT("RAD_AIR_COLUMN f=%llu id=%u originZcm=%.4f density2=%.7g falloff2=%.7g offset2Cm=%.3f fadeCm=%.3f tintOverride=%d"),
            Frame,Fog->GetUniqueID(),Fog->GetComponentLocation().Z,Extra.FogDensity,Extra.FogHeightFalloff,
            Extra.FogHeightOffset,Fog->VolumetricFogNearFadeInDistance,int32(Fog->bOverrideLightColorsWithFogInscatteringColors));
    }
    const auto ObserveKey = [&](const UDirectionalLightComponent* Sun, bool Island)
    {
        if (!Sun || !Shown(Sun) || !Sun->IsUsedAsAtmosphereSunLight()) return;
        ++Suns;
        const auto Angle = Sun->GetComponentRotation();
        UE_LOG(LogTemp, Display, TEXT("RAD_SUN f=%llu id=%u index=%d pitch=%.5f yaw=%.5f disk=%.5f intensity=%.6f temperature=%d kelvin=%.2f scatter=%.5f cast=%d dynamic=%d volumetric=%d atmosphere=%d onClouds=%d cloudShadow=%d extentKm=%.5f resolution=%.5f strength=%.5f sky=%.5f surface=%.5f island=%d"),
            Frame,Sun->GetUniqueID(),int32(Sun->GetAtmosphereSunLightIndex()),Angle.Pitch,Angle.Yaw,
            Sun->LightSourceAngle,Sun->Intensity,int32(Sun->bUseTemperature),Sun->Temperature,
            Sun->VolumetricScatteringIntensity,int32(Sun->CastShadows),int32(Sun->CastDynamicShadows),
            int32(Sun->bCastVolumetricShadow),int32(Sun->bCastShadowsOnAtmosphere),
            int32(Sun->bCastShadowsOnClouds),int32(Sun->bCastCloudShadows),Sun->CloudShadowExtent,
            Sun->CloudShadowMapResolutionScale,Sun->CloudShadowStrength,Sun->CloudShadowOnAtmosphereStrength,
            Sun->CloudShadowOnSurfaceStrength,int32(Island));
    };
    for (TActorIterator<ADirectionalLight> It(World); It; ++It)
        ObserveKey(It->FindComponentByClass<UDirectionalLightComponent>(),false);
    // ApplyNight registers its second atmosphere light directly on AIsland.
    // It can remain registered with zero intensity after a return to day.
    for (TActorIterator<AIsland> It(World); It; ++It)
    {
        TInlineComponentArray<UDirectionalLightComponent*> Keys;
        It->GetComponents(Keys);
        for (const auto* Key : Keys) ObserveKey(Key,true);
    }
    if (Family.Views.Num()==1 && Family.Views[0])
    {
        const auto& View=*Family.Views[0];
        const auto& P=View.FinalPostProcessSettings;
        const FVector Eye=View.ViewLocation;
        UE_LOG(LogTemp,Display,TEXT("RAD_LENS f=%llu eye=%.4f,%.4f,%.4f aim=%.5f,%.5f local=%d highlight=%.5f threshold=%.5f amount=%.5f"),
            Frame,Eye.X,Eye.Y,Eye.Z,View.ViewRotation.Pitch,View.ViewRotation.Yaw,int32(P.LocalExposureMethod),
            P.LocalExposureHighlightContrastScale,P.LocalExposureHighlightThreshold,P.LocalExposureHighlightThresholdStrength);
        UE_LOG(LogTemp,Display,TEXT("RAD_METER f=%llu key=%u method=%d low=%.7g high=%.7g up=%.7g down=%.7g localShadow=%.7g gammaW=%.7g"),
            Frame,View.GetViewKey(),int32(P.AutoExposureMethod),P.AutoExposureMinBrightness,
            P.AutoExposureMaxBrightness,P.AutoExposureSpeedUp,P.AutoExposureSpeedDown,
            P.LocalExposureShadowContrastScale,P.ColorGammaShadows.W);
        if (FParse::Param(FCommandLine::Get(),TEXT("HeightStudy")))
        {
            UE_LOG(LogTemp,Display,TEXT("WOOD_PP f=%llu hist=%.2f,%.2f pct=%.2f,%.2f biasCurve=%d localCurve=%d gi=%d indirect=%.3f leak=%.4f range_cm=%.1f ao=%.3f lumen=%.0f trace=%.0f hw=%.0f gdf=%.0f fog=%.0f"),
                Frame,P.HistogramLogMin,P.HistogramLogMax,P.AutoExposureLowPercent,P.AutoExposureHighPercent,
                int(P.AutoExposureBiasCurve!=nullptr),int(P.LocalExposureShadowContrastCurve!=nullptr),
                int(P.DynamicGlobalIlluminationMethod),P.IndirectLightingIntensity,P.LumenSkylightLeaking,P.LumenFullSkylightLeakingDistance,P.AmbientOcclusionIntensity,
                Setting(TEXT("r.Lumen.DiffuseIndirect.Allow")),Setting(TEXT("r.Lumen.TraceMeshSDFs.Allow")),
                Setting(TEXT("r.Lumen.HardwareRayTracing")),Setting(TEXT("r.AOGlobalDistanceField")),Setting(TEXT("r.Fog")));
            for (TActorIterator<ASkyLight> It(World); It; ++It)
                if (const auto* Sky=It->FindComponentByClass<USkyLightComponent>(); Sky && Shown(Sky))
                    UE_LOG(LogTemp,Display,TEXT("WOOD_FILL f=%llu intensity=%.5f shadow=%d indirect=%.3f scatter=%.3f movable=%d"),
                        Frame,Sky->Intensity,int(Sky->CastShadows),Sky->IndirectLightingIntensity,Sky->VolumetricScatteringIntensity,
                        int(Sky->Mobility==EComponentMobility::Movable));
        }
    }
    for (TActorIterator<AVolumetricCloud> It(World); It; ++It)
    {
        const auto* Cloud = It->FindComponentByClass<UVolumetricCloudComponent>();
        if (!Cloud || !Shown(Cloud)) continue;
        ++Clouds;
        const auto* Surface=Cloud->GetMaterial();
        UE_LOG(LogTemp,Display,TEXT("RAD_LAYER f=%llu interface=%s material=%s"),Frame,*GetPathNameSafe(Surface),
            Surface && Surface->GetMaterial() ? *Surface->GetMaterial()->GetPathName() : TEXT("None"));
        float Cover=0.f, Density=0.f;
        const bool HasCover=Surface && Surface->GetScalarParameterValue(
            FHashedMaterialParameterInfo(TEXT("Cloud_GlobalCoverage")),Cover);
        const bool HasDensity=Surface && Surface->GetScalarParameterValue(
            FHashedMaterialParameterInfo(TEXT("Cloud_GlobalDensity")),Density);
        UE_LOG(LogTemp, Display, TEXT("RAD_CLOUD f=%llu id=%u baseKm=%.5f heightKm=%.5f windward=%d hasCover=%d cover=%.7g hasDensity=%d density=%.7g"),
            Frame,Cloud->GetUniqueID(),Cloud->LayerBottomAltitude,Cloud->LayerHeight,
            int32(It->ActorHasTag(TEXT("WindwardCloud"))),int32(HasCover),Cover,int32(HasDensity),Density);
    }
    UE_LOG(LogTemp, Display, TEXT("RAD_FIELD f=%llu fogs=%d suns=%d clouds=%d fogShow=%d volumeShow=%d volume=%.0f grid=%.0f slices=%.0f temporal=%.0f weight=%.5f jitter=%.0f cloud=%.0f shadow=%.0f cap=%.0f newWeight=%.5f"),
        Frame,Fogs,Suns,Clouds,int32(Family.EngineShowFlags.Fog),int32(Family.EngineShowFlags.VolumetricFog),
        Setting(TEXT("r.VolumetricFog")),Setting(TEXT("r.VolumetricFog.GridPixelSize")),
        Setting(TEXT("r.VolumetricFog.GridSizeZ")),Setting(TEXT("r.VolumetricFog.TemporalReprojection")),
        Setting(TEXT("r.VolumetricFog.HistoryWeight")),Setting(TEXT("r.VolumetricFog.Jitter")),
        Setting(TEXT("r.VolumetricCloud")),Setting(TEXT("r.VolumetricCloud.ShadowMap")),
        Setting(TEXT("r.VolumetricCloud.ShadowMap.MaxResolution")),
        Setting(TEXT("r.VolumetricCloud.ShadowMap.TemporalFiltering.NewFrameWeight")));
}
}
#endif
