#include "Horizon.h"
#include "WindRamp.h"
#include "WildwoodStudio/StudioWaterWeatherWitness.h"
#include "WildwoodStudio/StudioRoute.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/GameStateBase.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "Containers/Ticker.h"
#include "Engine/Texture.h"
#include "Misc/Parse.h"

namespace
{
// A short editor-only observation of the active cloud layer. Weak handles
// leave texture lifetime and the streamer's residency decisions untouched.
void TraceCloudMips(UWorld* World,UMaterialInterface* Material)
{
    if (World->WorldType!=EWorldType::PIE || !FParse::Param(FCommandLine::Get(),TEXT("CloudMips"))) return;
    struct FSample
    {
        TWeakObjectPtr<UTexture> Texture;
        int32 Previous=-1;
    };
    TArray<UTexture*> Used;
    Material->GetUsedTextures(Used);
    TArray<FSample> Samples;
    for (UTexture* Texture : Used)
        if (Texture) Samples.Add(FSample{Texture});
    const FString View=World->GetName();
    const double Start=FPlatformTime::Seconds();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_CLOUD_MIPS start view=%s textures=%d frame=%llu"),
        *View,Samples.Num(),static_cast<unsigned long long>(GFrameCounter));
    auto Sample=[Owner=TWeakObjectPtr<UWorld>(World),View,Start,Samples=MoveTemp(Samples)](float) mutable
    {
        if (!Owner.IsValid()) return false;
        const double Age=FPlatformTime::Seconds()-Start;
        for (FSample& Entry : Samples)
        {
            const UTexture* Texture=Entry.Texture.Get();
            if (!Texture) continue;
            const auto& State=Texture->GetStreamableResourceState();
            const int32 Key=State.NumResidentLODs | (State.NumRequestedLODs<<8) |
                (State.MaxNumLODs<<16) | (int32(State.IsValid())<<24) | (int32(State.bSupportsStreaming)<<25);
            if (Key==Entry.Previous) continue;
            Entry.Previous=Key;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_CLOUD_MIPS view=%s age=%.3f frame=%llu asset=%s valid=%d stream=%d resident=%d requested=%d max=%d"),
                *View,Age,static_cast<unsigned long long>(GFrameCounter),*Texture->GetPathName(),
                int32(State.IsValid()),int32(State.bSupportsStreaming),int32(State.NumResidentLODs),
                int32(State.NumRequestedLODs),int32(State.MaxNumLODs));
        }
        if (Age<12.) return true;
        UE_LOG(LogTemp,Display,TEXT("GENESIS_CLOUD_MIPS end view=%s age=%.3f"),*View,Age);
        return false;
    };
    if (Sample(0.f))
        FTSTicker::GetCoreTicker().AddTicker(TEXT("WindwardCloudMips"),.05f,MoveTemp(Sample));
}
}
#endif

// Replicate the two ramp positions only when the host changes direction.
// Long swells respond more slowly than wind chop and vegetation. The carrier
// phase of all three waves continues across a reversal.
float AIsland::FrontProgress(double Time, bool SeaResponse) const
{
    Time=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),Time);
    const double Span=FMath::Max(1.,double(SeaResponse ? SwellRiseSeconds : WindRiseSeconds));
    const double Origin=SeaResponse ? WindFront.Z : WindFront.Y;
    const double Elapsed=FMath::Max(0.,Time-WindFront.X);
    return float(FMath::Clamp(Origin+(WindFront.W>0. ? Elapsed : -Elapsed)/Span,0.,1.));
}

FVector2D AIsland::WindAt(double ServerSeconds) const
{
    ServerSeconds=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),ServerSeconds);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // The same actual owner wind drives every consumer; never set only a
    // material MID to a different pretend weather vector.
    if(StudioRun)if(const auto Fixed=WildwoodStudio::WaterWeatherWitness::FixedWind(GetWorld(),HasAuthority());Fixed.IsSet())return Fixed.GetValue();
#endif
    if (HasFace()) return WindVelocity*Climate.WindAt(ServerSeconds);
    const float Blend=FMath::SmoothStep(0.f,1.f,FrontProgress(ServerSeconds,false));
    return WindVelocity*FMath::Lerp(1.f,WindMultiplier,Blend);
}

float AIsland::SwellAt(double ServerSeconds) const
{
    ServerSeconds=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),ServerSeconds);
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
    Time=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),Time);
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
            WindLayer=Layer;
#if WITH_EDITOR
            TraceCloudMips(GetWorld(),CloudSurface);
#endif
            UE_LOG(LogTemp,Display,TEXT("GENESIS_CLOUD linked key=%s initial=%s"),*Key.ToString(),*CloudDefault.ToString());
            return;
        }
    }
}

void AIsland::ApplyLocalWindEdit(TFunctionRef<void()> Edit)
{
    if (!HasAuthority() || GetNetMode()!=NM_Standalone || !GetWorld()) return;
    const AGameStateBase* State=GetWorld()->GetGameState();
    const double Now=GetWorld()->GetTimeSeconds();
    const double Time=State ? State->GetServerWorldTimeSeconds() : Now;
    const FVector2D OldWind=WindVelocity;
    const double OldDrift=CloudDrift;
    const double OldTravel=CloudTravelAt(Time);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const float OldMultiplier=WindMultiplier,OldRise=WindRiseSeconds;
#endif
    Edit();
    const double Travel=CloudTravelAt(Time);
    CloudTravelOffset.X+=Coast::CloudDistance(OldWind.X,OldDrift,OldTravel)-Coast::CloudDistance(WindVelocity.X,CloudDrift,Travel);
    CloudTravelOffset.Y+=Coast::CloudDistance(OldWind.Y,OldDrift,OldTravel)-Coast::CloudDistance(WindVelocity.Y,CloudDrift,Travel);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (CloudSurface && Now>=.001 && FParse::Param(FCommandLine::Get(),TEXT("RadianceReview")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RadianceCloudEdit")))
    {
        const double Length=FVector2D(CloudDefault.R,CloudDefault.G).Size();
        UE_LOG(LogTemp,Display,TEXT("RAD_CLOUD_EDIT time=%.12g now=%.12g old=%.15g,%.15g,%.15g,%.15g new=%.15g,%.15g,%.15g,%.15g offset=%.15g,%.15g length=%.12g predictedRG=%.9g,%.9g oldFront=%.9g,%.9g newFront=%.9g,%.9g"),
            Time,Now,OldWind.X,OldWind.Y,OldDrift,OldTravel,WindVelocity.X,WindVelocity.Y,double(CloudDrift),Travel,
            CloudTravelOffset.X,CloudTravelOffset.Y,Length,
            float(Coast::CloudControl(WindVelocity.X,CloudDrift,Travel,CloudTravelOffset.X,Length,Now)),
            float(Coast::CloudControl(WindVelocity.Y,CloudDrift,Travel,CloudTravelOffset.Y,Length,Now)),
            OldMultiplier,OldRise,WindMultiplier,WindRiseSeconds);
    }
#endif
}

void AIsland::UpdateClouds(double Time,double Now)
{
    if (Ready && GetNetMode()==NM_Standalone && GetWorld() && GetWorld()->IsGameWorld())
    {
        const auto* Layer=WindLayer.Get();
        const bool Linked=CloudSurface && Layer && Layer->IsRegistered() &&
            Layer->GetWorld()==GetWorld() && Layer->GetMaterial()==CloudSurface.Get();
        LightResponse.Present(Sun.Get(),Mist.Get(),IsWildwood(),RainStrength(Time),GroundWetness(Time),
            DaylightWeight(),Linked,IsWildwood());
    }
    else LightResponse.Reset();
    if (!CloudSurface || Now<.001) return;
    // The engine layer multiplies its vector by a local clock. Use mean
    // travel since map start to avoid moving the whole sky on a gust.
    const double Travel=CloudTravelAt(Time);
    const double Length=FVector2D(CloudDefault.R,CloudDefault.G).Size();
    const FLinearColor Drift(Coast::CloudControl(WindVelocity.X,CloudDrift,Travel,CloudTravelOffset.X,Length,Now),
        Coast::CloudControl(WindVelocity.Y,CloudDrift,Travel,CloudTravelOffset.Y,Length,Now),CloudDefault.B,CloudDefault.A);
    if (Drift!=LastCloudVector)
    {
        CloudSurface->SetVectorParameterValue(CloudWindKey,Drift);
        LastCloudVector=Drift;
    }
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool InspectCloud=FParse::Param(FCommandLine::Get(),TEXT("RadianceReview")) &&
        FParse::Param(FCommandLine::Get(),TEXT("RadianceCloudEdit")) &&
        FParse::Param(FCommandLine::Get(),TEXT("BookRoute"));
    if (InspectCloud && GetNetMode()==NM_Standalone && IsWildwood())
    {
        FLinearColor Value=FLinearColor::Transparent;
        const bool Read=CloudSurface->GetVectorParameterValue(FHashedMaterialParameterInfo(CloudWindKey),Value);
        UE_LOG(LogTemp,Display,TEXT("RAD_CLOUD_MID f=%llu time=%.15g now=%.15g travel=%.15g wind=%.15g,%.15g drift=%.9g read=%d rgba=%.9g,%.9g,%.9g,%.9g"),
            GFrameCounter,Time,Now,Travel,WindVelocity.X,WindVelocity.Y,CloudDrift,int32(Read),Value.R,Value.G,Value.B,Value.A);
    }
#endif
}
