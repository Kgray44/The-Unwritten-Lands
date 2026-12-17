#include "Horizon.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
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
        DayAngle=Light->GetComponentRotation();
        DayTemperature=Light->Temperature;
        DayIntensity=Light->Intensity;
        break;
    }
    for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It)
    {
        auto* Sky=It->FindComponentByClass<USkyLightComponent>();
        if (!Sky || Sky->Mobility!=EComponentMobility::Movable) continue;
        Fill=Sky;
        DayFill=Sky->Intensity;
        break;
    }
    for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It)
    {
        auto* Fog=It->FindComponentByClass<UExponentialHeightFogComponent>();
        if (!Fog) continue;
        Mist=Fog;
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
    if (DefaultSun && Shower==0.f && LastShower==0.f) return;
    const float Progress=DefaultSun ? 1.f : FMath::Clamp(float((Time-SunStart)/FMath::Max(1.f,EveningSeconds)),0.f,1.f);
    const float T=FMath::SmoothStep(0.f,1.f,Evening ? Progress : 1.f-Progress);
    if (LastLight==T && LastShower==Shower) return;
    const bool LightChanged=LastLight!=T;
    LastLight=T;
    LastShower=Shower;
    FRotator Angle=DayAngle;
    Angle.Pitch=FMath::Lerp(DayAngle.Pitch,-double(EveningElevation),T);
    Angle.Yaw+=EveningTurn*T;
    Sun->SetWorldRotation(Angle);
    // Rain on ordinary islands preserves the daylight clock and camera.
    // Restore actual map defaults rather than a hard-coded clear profile.
    Sun->SetTemperature(FMath::Lerp(FMath::Lerp(DayTemperature,5300.f,T),6500.f,Shower));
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
