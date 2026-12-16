#include "Horizon.h"
#include "WindRamp.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Engine/World.h"

// Replicate the two ramp positions only when the host changes direction.
// Long swells respond more slowly than wind chop and vegetation. The carrier
// phase of all three waves continues across a reversal.
float AIsland::FrontProgress(double Time, bool SeaResponse) const
{
    const double Span=FMath::Max(1.,double(SeaResponse ? SwellRiseSeconds : WindRiseSeconds));
    const double Origin=SeaResponse ? WindFront.Z : WindFront.Y;
    const double Elapsed=FMath::Max(0.,Time-WindFront.X);
    return float(FMath::Clamp(Origin+(WindFront.W>0. ? Elapsed : -Elapsed)/Span,0.,1.));
}

FVector2D AIsland::WindAt(double ServerSeconds) const
{
    if (HasFace()) return WindVelocity*Climate.WindAt(ServerSeconds);
    const float Blend=FMath::SmoothStep(0.f,1.f,FrontProgress(ServerSeconds,false));
    return WindVelocity*FMath::Lerp(1.f,WindMultiplier,Blend);
}

float AIsland::SwellAt(double ServerSeconds) const
{
    if (HasFace()) return Climate.SwellAt(ServerSeconds);
    const float Blend=FMath::SmoothStep(0.f,1.f,FrontProgress(ServerSeconds,true));
    return FMath::Clamp(SwellGain*FMath::Lerp(1.f,SwellMultiplier,Blend),0.f,2.f);
}

bool AIsland::TurnWind()
{
    if (!HasAuthority()) return false;
    const double Time=GetWorld()->GetTimeSeconds();
    WindHistory=ExposureAt(Time);
    WindFront=FVector4(Time,FrontProgress(Time,false),FrontProgress(Time,true),WindFront.W>0. ? 0. : 1.);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_WIND rising=%d air=%.3f sea=%.3f"),
        WindFront.W>0.,WindFront.Y,WindFront.Z);
    return WindFront.W>0.;
}

double AIsland::ExposureAt(double Time) const
{
    return WindHistory+Coast::WindExposure(Time-WindFront.X,WindFront.Y,WindFront.W>0.,WindRiseSeconds);
}

void AIsland::FindCloudLayer()
{
    if (GetNetMode()==NM_DedicatedServer) return;
    for (TActorIterator<AVolumetricCloud> It(GetWorld()); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("WindwardCloud"))) continue;
        auto* Layer=It->FindComponentByClass<UVolumetricCloudComponent>();
        UMaterialInterface* Parent=Layer ? Layer->GetMaterial() : nullptr;
        if (!Parent) continue;
        for (FName Key : {FName(TEXT("Layout_WindControls")),FName(TEXT("CloudWind"))})
        {
            if (!Parent->GetVectorParameterValue(FHashedMaterialParameterInfo(Key),CloudDefault)) continue;
            CloudSurface=UMaterialInstanceDynamic::Create(Parent,this);
            if (!CloudSurface) return;
            CloudWindKey=Key;
            Layer->SetMaterial(CloudSurface);
            UE_LOG(LogTemp,Display,TEXT("GENESIS_CLOUD linked key=%s initial=%s"),*Key.ToString(),*CloudDefault.ToString());
            return;
        }
    }
}

void AIsland::UpdateClouds(double Time,double Now)
{
    if (!CloudSurface || Now<.001) return;
    // The engine layer multiplies its vector by a local clock. Use mean
    // travel since map start to avoid moving the whole sky on a gust.
    const double Travel=CloudTravelAt(Time);
    const double Scale=CloudDrift*FVector2D(CloudDefault.R,CloudDefault.G).Size()*Travel/(Now*6.32455532);
    const FLinearColor Drift(WindVelocity.X*Scale,WindVelocity.Y*Scale,CloudDefault.B,CloudDefault.A);
    if (Drift==LastCloudVector) return;
    CloudSurface->SetVectorParameterValue(CloudWindKey,Drift);
    LastCloudVector=Drift;
}
