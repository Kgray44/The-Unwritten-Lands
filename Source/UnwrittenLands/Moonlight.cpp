#include "Horizon.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
void BuildStars(UProceduralMeshComponent& Sky, const FVector& Moon)
{
    // Distant, angular quads. Even at the edge of a 1km island the
    // parallax is less than a milliradian. No view-dependent mesh updates.
    TArray<FVector> Points;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Colors;
    auto Add=[&](FVector Dir,double Radius,FLinearColor Tint)
    {
        const FVector Right=(FVector::UpVector ^ Dir).GetSafeNormal()*Radius;
        const FVector Up=Dir ^ Right;
        const int32 N=Points.Num();
        constexpr double Range=1.5e8;
        Points.Append({(Dir-Right+Up)*Range,(Dir+Right+Up)*Range,
                       (Dir+Right-Up)*Range,(Dir-Right-Up)*Range});
        UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
        Colors.Append({Tint,Tint,Tint,Tint});
        Indices.Append({N,N+1,N+2,N,N+2,N+3});
    };
    Add(Moon,.014,FLinearColor::White);
    FRandomStream Random(268589);
    for (int32 I=0; I<3100; ++I)
    {
        const double Z=Random.FRandRange(.035f,1.f);
        const double A=Random.FRand()*2.*UE_DOUBLE_PI;
        const double R=FMath::Sqrt(1.-Z*Z);
        const FVector Dir(R*FMath::Cos(A),R*FMath::Sin(A),Z);
        if ((Dir|Moon)>.99984) continue;
        const float Power=FMath::Pow(Random.FRand(),5.f);
        const float Warm=Random.FRand();
        const float Gain=(.07f+.93f*Power)*FMath::SmoothStep(.035f,.25f,float(Z));
        Add(Dir,.0011+.0014*Power,FLinearColor(.69f+.31f*Warm,.85f,1.f-.34f*Warm,0.f)*Gain);
    }
    Sky.CreateMeshSection_LinearColor(0,Points,Indices,{},UV,{}, {}, {},Colors,{},false,false);
}
}

void AIsland::ApplyNight(float Amount)
{
    Daylight=1.f-FMath::Clamp(Amount,0.f,1.f);
    if (GetNetMode()==NM_DedicatedServer || (Amount<=0.f && !Moonlight.IsValid())) return;
    constexpr auto Flags=RF_Transient|RF_DuplicateTransient;
    if (!Moonlight.IsValid())
    {
        const FVector Direction=FRotator(MoonElevation,MoonBearing,0.).Vector();
        auto* Key=NewObject<UDirectionalLightComponent>(this,NAME_None,Flags);
        Key->SetMobility(EComponentMobility::Movable);
        Key->SetWorldRotation((-Direction).Rotation());
        Key->SetLightSourceAngle(1.54f);
        Key->SetLightColor(FLinearColor(.64f,.79f,1.f),false);
        Key->SetAtmosphereSunLight(true);
        Key->SetAtmosphereSunLightIndex(1);
        Key->SetAtmosphereSunDiskColorScale(FLinearColor::Black);
        Key->bCastCloudShadows=true;
        Key->CloudShadowMapResolutionScale=MoonCloudResolution;
        Key->SetSpecularScale(MoonSpecular);
        Key->SetIntensity(0.f);
        Key->RegisterComponent();
        Moonlight=Key;

        auto* Meter=NewObject<UPostProcessComponent>(this,NAME_None,Flags);
        Meter->bUnbound=true;
        Meter->BlendWeight=0.f;
        Meter->Priority=2.f;
        auto& S=Meter->Settings;
        S.bOverride_AutoExposureMinBrightness=true;
        S.bOverride_AutoExposureMaxBrightness=true;
        S.AutoExposureMinBrightness=NightExposureEV-1.f;
        S.AutoExposureMaxBrightness=NightExposureEV;
        S.bOverride_AutoExposureSpeedDown=true;
        S.AutoExposureSpeedDown=2.2f;
        S.bOverride_LocalExposureShadowContrastScale=true;
        S.LocalExposureShadowContrastScale=.67f;
        S.bOverride_ColorGammaShadows=true;
        S.ColorGammaShadows=FVector4(1.0,1.0,1.0,NightShadowGamma);
        Meter->RegisterComponent();
        Eyes=Meter;

        if (NightSkyMaterial)
        {
            auto* Sky=NewObject<UProceduralMeshComponent>(this,NAME_None,Flags);
            Sky->SetWorldLocation(GetActorLocation());
            Sky->SetCanEverAffectNavigation(false);
            Sky->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Sky->SetCastShadow(false);
            Sky->SetVisibleInRayTracing(false);
            Sky->SetVisibility(false);
            BuildStars(*Sky,Direction);
            Sky->SetMaterial(0,NightSkyMaterial);
            StarSurface=Sky->CreateDynamicMaterialInstance(0);
            Sky->RegisterComponent();
            NightSky=Sky;
        }
    }
    const float Dark=FMath::SmoothStep(.45f,1.f,Amount);
    Moonlight->SetIntensity(MoonLux*Dark);
    Eyes->BlendWeight=Dark;
    if (NightSky.IsValid() && StarSurface.IsValid())
    {
        const float Disk=FMath::SmoothStep(.72f,.98f,Amount);
        StarSurface->SetScalarParameterValue(TEXT("MoonLight"),.44f*Disk);
        StarSurface->SetScalarParameterValue(TEXT("StarLight"),.065f*FMath::Square(Disk));
        NightSky->SetVisibility(Disk>0.f);
    }
}
