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

void AIsland::FindSun()
{
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        auto* Light=It->FindComponentByClass<UDirectionalLightComponent>();
        if (!Light || Light->Mobility!=EComponentMobility::Movable || !Light->IsUsedAsAtmosphereSunLight()) continue;
        Sun=Light;
        DayAngle=Light->GetComponentRotation();
        DayTemperature=Light->Temperature;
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
    if (!Sun.IsValid() || (!Evening && SunStart==0.)) return;
    const float Progress=FMath::Clamp(float((Time-SunStart)/FMath::Max(1.f,EveningSeconds)),0.f,1.f);
    const float T=FMath::SmoothStep(0.f,1.f,Evening ? Progress : 1.f-Progress);
    if (LastLight==T) return;
    LastLight=T;
    FRotator Angle=DayAngle;
    Angle.Pitch=FMath::Lerp(DayAngle.Pitch,-double(EveningElevation),T);
    Angle.Yaw+=EveningTurn*T;
    Sun->SetWorldRotation(Angle);
    Sun->SetTemperature(FMath::Lerp(DayTemperature,5300.f,T));
    if (Fill.IsValid()) Fill->SetIntensity(DayFill*(1.f+.30f*T));
    if (Mist.IsValid())
    {
        Mist->SetFogDensity(Density*(1.f-.25f*T));
        Mist->SetFogHeightFalloff(Falloff*(1.f+.12f*T));
        Mist->SetStartDistance(FogStart+1200.f*T);
    }
    if (Progress>=1.f)
        UE_LOG(LogTemp,Display,TEXT("GENESIS_LIGHT evening=%d pitch=%.2f yaw=%.2f"),Evening,Angle.Pitch,Angle.Yaw);
}
