#pragma once

#include "CoreMinimal.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"

namespace Radiance
{
// Retain a baseline per island, not per view. Handles are weak to permit
// normal travel. Core owns the two independent activation decisions.
class FDaylight
{
    TWeakObjectPtr<UDirectionalLightComponent> Key;
    TWeakObjectPtr<UExponentialHeightFogComponent> Haze;
    float OriginalScatter=0.f, WrittenScatter=0.f;
    float OriginalPhase=0.f, WrittenPhase=0.f;
    float OriginalStrength=0.f, WrittenStrength=0.f;
    bool OriginalVolume=false;
    bool Shafts=false, Clouds=false, YieldShafts=false, YieldClouds=false;

    void ReleaseShafts()
    {
        if (!Shafts) return;
        if (auto* Light=Key.Get(); Light && Light->VolumetricScatteringIntensity==WrittenScatter)
            Light->SetVolumetricScatteringIntensity(OriginalScatter);
        if (auto* Fog=Haze.Get())
        {
            if (Fog->VolumetricFogScatteringDistribution==WrittenPhase)
                Fog->SetVolumetricFogScatteringDistribution(OriginalPhase);
            if (!OriginalVolume && Fog->bEnableVolumetricFog)
                Fog->SetVolumetricFog(false);
        }
        Shafts=false;
    }

    static void ShadowStrength(UDirectionalLightComponent& Light,float Value)
    {
        // UE 5.9 has no setter for this scalar. Refresh the proxy only at
        // admission or withdrawal, never per cloud, frame or weather step.
        if (Light.CloudShadowStrength==Value) return;
        Light.CloudShadowStrength=Value;
        Light.MarkRenderStateDirty();
    }

    void ReleaseClouds()
    {
        if (Clouds)
            if (auto* Light=Key.Get(); Light && Light->CloudShadowStrength==WrittenStrength)
                ShadowStrength(*Light,OriginalStrength);
        Clouds=false;
    }

public:
    void Reset()
    {
        ReleaseShafts();
        ReleaseClouds();
        Key.Reset();
        Haze.Reset();
        YieldShafts=YieldClouds=false;
    }

    void Apply(UDirectionalLightComponent* Light,UExponentialHeightFogComponent* Fog,
               bool Forest,double Rain,double Wet,double Day,bool UseShafts,bool UseClouds)
    {
        check(IsInGameThread());
        if (!UseShafts && !UseClouds) { Reset(); return; }
        if (!IsValid(Light) || !Light->IsRegistered() || Light->Mobility!=EComponentMobility::Movable ||
            !Light->IsUsedAsAtmosphereSunLight() || Light->GetAtmosphereSunLightIndex()!=0)
        {
            Reset();
            return;
        }
        if (Key.Get()!=Light) { Reset(); Key=Light; }
        if (!IsValid(Fog)) Fog=nullptr;
        if (Haze.Get()!=Fog || (Shafts && !Fog))
        {
            ReleaseShafts();
            Haze=Fog;
            YieldShafts=false;
        }

        if (!UseClouds) YieldClouds=false;
        if (Clouds && Light->CloudShadowStrength!=WrittenStrength)
        {
            Clouds=false;
            YieldClouds=UseClouds;
        }
        if (!UseClouds || !Light->bCastCloudShadows || !(Light->CloudShadowStrength>0.f) ||
            !(Light->CloudShadowOnSurfaceStrength>0.f && Light->CloudShadowOnAtmosphereStrength>0.f))
            ReleaseClouds();
        else if (!Clouds && !YieldClouds)
        {
            OriginalStrength=Light->CloudShadowStrength;
            WrittenStrength=FMath::Max(OriginalStrength,FMath::Min(.68f,1.45f*OriginalStrength));
            if (WrittenStrength>OriginalStrength)
            {
                ShadowStrength(*Light,WrittenStrength);
                Clouds=true;
            }
        }

        if (!UseShafts) YieldShafts=false;
        if (Shafts && (!Fog || !Fog->bEnableVolumetricFog ||
            Fog->VolumetricFogScatteringDistribution!=WrittenPhase ||
            Light->VolumetricScatteringIntensity!=WrittenScatter))
        {
            ReleaseShafts();
            YieldShafts=UseShafts;
        }
        if (!UseShafts || YieldShafts || !Fog || !Fog->IsRegistered() ||
            Fog->GetWorld()!=Light->GetWorld() || !Light->CastShadows || !Light->CastDynamicShadows ||
            !Light->bCastVolumetricShadow || !Light->IsVisible() || !Fog->IsVisible() ||
            !(Light->VolumetricScatteringIntensity>0.f && Fog->VolumetricFogDistance>0.f &&
              Fog->VolumetricFogExtinctionScale>0.f) ||
            !FMath::IsFinite(Day) || !FMath::IsFinite(Wet) || !FMath::IsFinite(Rain))
        {
            ReleaseShafts();
            return;
        }
        if (!Shafts)
        {
            OriginalVolume=Fog->bEnableVolumetricFog;
            OriginalPhase=Fog->VolumetricFogScatteringDistribution;
            OriginalScatter=WrittenScatter=Light->VolumetricScatteringIntensity;
            WrittenPhase=OriginalPhase;
            if (!OriginalVolume) Fog->SetVolumetricFog(true);
            Shafts=true;
        }
        // The phase applies to moonlight and local sources too. Return to
        // the authored lobe through the existing night blend and heavy rain.
        // Keep the volume allocation stable while the trial is active.
        const double Blend=FMath::SmoothStep(.12,.90,Day)*(1.-FMath::SmoothStep(.15,.80,Rain));
        const float Peak=OriginalPhase>=0.f ? FMath::Max(OriginalPhase,.38f) : OriginalPhase;
        const float Phase=Blend<=0. ? OriginalPhase :
            (Blend>=1. ? Peak : FMath::Lerp(OriginalPhase,Peak,float(Blend)));
        if (FMath::Abs(Phase-WrittenPhase)>.002f ||
            ((Blend<=0. || Blend>=1.) && WrittenPhase!=Phase))
        {
            Fog->SetVolumetricFogScatteringDistribution(Phase);
            WrittenPhase=Fog->VolumetricFogScatteringDistribution;
        }
        // Keep the existing fog density, extinction, falloff, colour and range.
        // Late sun through wet, clearing woods has the strongest response.
        const double Elevation=-Light->GetComponentRotation().Pitch;
        const double Low=FMath::SmoothStep(1.,7.,Elevation)*(1.-FMath::SmoothStep(14.,46.,Elevation));
        const double Clearing=FMath::Clamp(Wet,0.,1.)*(1.-FMath::Clamp(Rain,0.,1.));
        const double DryKey=FMath::Clamp(Day,0.,1.)*(1.-FMath::SmoothStep(.05,.75,Rain));
        const double Gain=DryKey*((Forest ? .30 : .16)*Low+.16*Clearing);
        const float Target=OriginalScatter*float(1.+Gain);
        // Skip duplicate writes. Restore the exact authored value at zero gain.
        if (FMath::Abs(Target-WrittenScatter)>.002f || (Gain==0. && WrittenScatter!=OriginalScatter))
        {
            Light->SetVolumetricScatteringIntensity(Target);
            WrittenScatter=Light->VolumetricScatteringIntensity;
        }
    }
};
}
