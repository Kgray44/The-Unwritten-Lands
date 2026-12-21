#include "Horizon.h"
#include "Verdant/WoodlandDisplay.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "UI/FieldVideo.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"

void AIsland::FindSun()
{
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();
        if (!Light || Light->Mobility!=EComponentMobility::Movable || !Light->IsUsedAsAtmosphereSunLight()) continue;
        Sun=Light;
        FieldVideo::KeyLight(Light);
        DayAngle=Light->GetComponentRotation();
        DayTemperature=Light->Temperature;
        DayUsesTemperature=Light->bUseTemperature;
        DayIntensity=Light->Intensity;
        break;
    }
    for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
    {
        auto* Sky=It->FindComponentByClass<USkyLightComponent>();
        if (!Sky || Sky->Mobility!=EComponentMobility::Movable) continue;
        Fill=Sky;
        DayFill=Sky->Intensity;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        int32 Mode=0;
        if (Verdant::Wildwood::ReviewLayer(TEXT("HeightStudy")) &&
            FParse::Param(FCommandLine::Get(),TEXT("ClearDayShoulder")) &&
            FParse::Value(FCommandLine::Get(),TEXT("ShadeMode="),Mode) && (Mode==2 || Mode==6))
        {
            DayFill*=.5f;
            Sky->SetIntensity(DayFill);
        }
#endif
        break;
    }
    for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
    {
        auto* Fog=It->FindComponentByClass<UExponentialHeightFogComponent>();
        if (!Fog) continue;
        Mist=Fog;
        // Ease the clear Windward veil. Match only the stock single layer
        // and keep the same dry baseline after a shower or a trip to dusk.
        // The forest volume still uses its optical-depth limit and sun phase.
        if (!IsShowcase() && GetWorld()->GetMapName().EndsWith(TEXT("L_Windward")) &&
            FMath::IsNearlyEqual(Fog->FogDensity,.012f,1.e-6f) &&
            FMath::IsNearlyEqual(Fog->FogHeightFalloff,.22f,1.e-5f) &&
            Fog->SecondFogData.FogDensity==0.f)
            Fog->SetFogDensity(.0096f);
        Density=Fog->FogDensity;
        Falloff=Fog->FogHeightFalloff;
        FogStart=Fog->StartDistance;
        break;
    }
}

bool AIsland::ReverseDaylight()
{
    if (!HasAuthority() || !Sun.IsValid()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    const double Seconds=FMath::Max(1.f,EveningSeconds);
    const double Progress=(!Evening && SunStart==0.) ? 1. : FMath::Clamp((Now-SunStart)/Seconds,0.,1.);
    SunStart=Now-(1.-Progress)*Seconds;
    Evening=!Evening;
    ForceNetUpdate();
    return true;
}

void AIsland::UpdateSun(double Time)
{
    if (!Sun.IsValid()) return;
    const bool DefaultSun=!Evening && SunStart==0.;
    const float Shower=RainStrength(Time);
    static const bool Neutral=Verdant::Wildwood::ReviewLayer(TEXT("WoodlandNeutralSun"));
    const float Warmth=(!Neutral && Ready && Recipe.ForestVersion==2 && IsWildwood()) ?
        FMath::Clamp(WoodlandWarmth,0.f,1.f) : 0.f;
    const bool PaletteChanged=Warmth!=AppliedWarmth;
    if (DefaultSun && Shower==0.f && LastShower==0.f && !PaletteChanged) return;
    const float Progress=DefaultSun ? 1.f : FMath::Clamp(float((Time-SunStart)/FMath::Max(1.f,EveningSeconds)),0.f,1.f);
    const float T=FMath::SmoothStep(0.f,1.f,Evening ? Progress : 1.f-Progress);
    const bool ClockUnchanged=LastLight==T && LastShower==Shower;
    if (ClockUnchanged && !PaletteChanged) return;
    if (PaletteChanged)
    {
        AppliedWarmth=Warmth;
        Sun->SetUseTemperature(DayUsesTemperature || Warmth>0.f);
    }
    // Warm the beam while leaving skylight, exposure and shadow detail alone.
    // Keep a warmer authored sun. The same shower removes the extra amber.
    const float Original=FMath::Lerp(DayTemperature,5300.f,T);
    const float Gold=FMath::Min(Original,FMath::Lerp(4510.f,3850.f,T));
    const float Kelvin=FMath::Lerp(FMath::Lerp(Original,Gold,Warmth),6500.f,Shower);
    Sun->SetTemperature(Kelvin);
    if (PaletteChanged)
        UE_LOG(LogTemp,Display,TEXT("WOODLAND_SUN warmth=%.2f day_K=%.0f key_K=%.0f"),Warmth,DayTemperature,Kelvin);
    if (ClockUnchanged) return;
    const bool LightChanged=LastLight!=T;
    LastLight=T;
    LastShower=Shower;
    FRotator Angle=DayAngle;
    Angle.Pitch=FMath::Lerp(DayAngle.Pitch,-double(EveningElevation),T);
    Angle.Yaw+=EveningTurn*T;
    Sun->SetWorldRotation(Angle);
    // Rain on ordinary islands preserves the daylight clock and camera.
    // Restore actual map defaults rather than a hard-coded clear profile.
    Sun->SetIntensity(DayIntensity*(1.f-.72f*Shower));
    if (Fill.IsValid()) Fill->SetIntensity(DayFill*(1.f+.30f*T)*(1.f-.12f*Shower));
    if (CloudSurface && Climate.RainEpoch>=0.)
    {
        if (!HasCloudBaseline)
            HasCloudBaseline=CloudSurface->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Cloud_GlobalCoverage")),ClearCoverage)
                && CloudSurface->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Cloud_GlobalDensity")),ClearDensity);
        if (HasCloudBaseline)
        {
            CloudSurface->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),FMath::Lerp(ClearCoverage,.28f,Shower));
            CloudSurface->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),FMath::Lerp(ClearDensity,.032f,Shower));
        }
    }
    if (Mist.IsValid())
    {
        Mist->SetFogDensity(FMath::Lerp(Density*(1.f-.25f*T),.044f,Shower));
        Mist->SetFogHeightFalloff(FMath::Lerp(Falloff*(1.f+.12f*T),.23f,Shower));
        Mist->SetStartDistance(FMath::Lerp(FogStart+1200.f*T,120.f,Shower));
    }
    if (Progress>=1.f && LightChanged)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_LIGHT evening=%d pitch=%.2f yaw=%.2f"),Evening,Angle.Pitch,Angle.Yaw);
}
