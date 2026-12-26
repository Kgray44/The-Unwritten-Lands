#include "CoastClimate.h"
#include "WildwoodStudio/StudioRoute.h"
#include "Horizon.h"
#include "WindRamp.h"
#include "CoastRain.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void AIsland::SetFaceDefaults()
{
    {
        auto& P=Faces.AddDefaulted_GetRef();
        P.Title=TEXT("Morning Stillness");
        P.Elevation=6.5f;
        P.Yaw=-175.f;
        P.Light=5.8f;
        P.Kelvin=6350.f;
        P.Sky=1.25f;
        P.Fog=0.0192f;
        P.Falloff=0.55f;
        P.StartCm=250.f;
        P.CloudCover=-0.32f;
        P.CloudDensity=0.0055f;
        P.Wind=0.16f;
        P.Gust=0.25f;
        P.Swell=0.32f;
        P.Foam=0.3f;
        P.Surf=0.65f;
    }
    {
        auto& P=Faces.AddDefaulted_GetRef();
        P.Title=TEXT("Golden Coast");

    }
    {
        auto& P=Faces.AddDefaulted_GetRef();
        P.Title=TEXT("Passing Squall");
        P.Rain=.58f;
        P.Elevation=17.f;
        P.Yaw=165.f;
        P.Light=4.5f;
        P.Kelvin=6300.f;
        P.Sky=1.06f;
        P.Fog=0.021f;
        P.Falloff=0.28f;
        P.StartCm=360.f;
        P.CloudCover=0.01f;
        P.CloudDensity=0.018f;
        P.Wind=1.65f;
        P.Gust=0.86f;
        P.Swell=1.24f;
        P.Foam=1.05f;
        P.Surf=1.06f;
    }
    {
        auto& P=Faces.AddDefaulted_GetRef();
        P.Title=TEXT("Ocean Tempest");
        P.Rain=1.f;
        P.Elevation=20.f;
        P.Yaw=141.f;
        P.Light=3.2f;
        P.Kelvin=6500.f;
        P.Sky=0.95f;
        P.Fog=0.044f;
        P.Falloff=0.23f;
        P.StartCm=120.f;
        P.CloudCover=0.28f;
        P.CloudDensity=0.032f;
        P.Wind=2.8f;
        P.Swell=1.88f;
        P.Foam=1.36f;
        P.Surf=1.2f;
    }
    {
        auto& P=Faces.AddDefaulted_GetRef();
        P.Title=TEXT("Moonlit Waters");
        P.Moon=1.f;
        P.Elevation=-8.f;
        P.Yaw=-167.f;
        P.Light=0.f;
        P.Kelvin=5900.f;
        P.Sky=3.f;
        P.Fog=0.014f;
        P.Falloff=0.3f;
        P.StartCm=700.f;
        P.CloudCover=-0.37f;
        P.CloudDensity=0.006f;
        P.Wind=0.38f;
        P.Gust=0.33f;
        P.Swell=0.69f;
        P.Foam=0.55f;
        P.Surf=0.74f;
    }
}

FCoastClimate AIsland::ClimateAt(double Time) const
{
    Time=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),Time);
    if (!HasFace())
    {
        FCoastClimate C;
        C.Title=TEXT("Local weather");
        if (Sun.IsValid())
        {
            C.Elevation=-Sun->GetComponentRotation().Pitch;
            C.Yaw=Sun->GetComponentRotation().Yaw;
            C.Light=Sun->Intensity;
            C.Kelvin=Sun->Temperature;
        }
        if (Mist.IsValid())
        {
            C.Fog=Mist->FogDensity;
            C.Falloff=Mist->FogHeightFalloff;
            C.StartCm=Mist->StartDistance;
        }
        C.Sky=Fill.IsValid() && DayFill>0.f ? Fill->Intensity/DayFill : 1.f;
        C.Wind=FMath::Lerp(1.f,WindMultiplier,FMath::SmoothStep(0.f,1.f,FrontProgress(Time,false)));
        C.Swell=SwellAt(Time);
        C.Rain=RainStrength(Time);
        if (CloudSurface)
        {
            CloudSurface->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Cloud_GlobalCoverage")),C.CloudCover);
            CloudSurface->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("Cloud_GlobalDensity")),C.CloudDensity);
        }
        return C;
    }
    const auto& A=Climate.From;
    const auto& B=Climate.To;
    const float Age=float((Time-Climate.Epoch)/Climate.Duration);
    const float Air=FMath::SmoothStep(0.f,.55f,Age);
    const float SkyT=FMath::SmoothStep(0.f,.85f,Age);
    const float Damp=FMath::SmoothStep(.08f,1.12f,Age);
    FCoastClimate C;
    C.Title=B.Title;
    C.Elevation=FMath::Lerp(A.Elevation,B.Elevation,SkyT);
    C.Yaw=FRotator::NormalizeAxis(A.Yaw+FMath::FindDeltaAngleDegrees(A.Yaw,B.Yaw)*SkyT);
    C.Light=FMath::Lerp(A.Light,B.Light,SkyT);
    C.Moon=FMath::Lerp(A.Moon,B.Moon,SkyT);
    C.Kelvin=FMath::Lerp(A.Kelvin,B.Kelvin,SkyT);
    C.Sky=FMath::Lerp(A.Sky,B.Sky,SkyT);
    C.Fog=FMath::Lerp(A.Fog,B.Fog,Damp);
    C.Falloff=FMath::Lerp(A.Falloff,B.Falloff,Damp);
    C.StartCm=FMath::Lerp(A.StartCm,B.StartCm,Damp);
    C.CloudCover=FMath::Lerp(A.CloudCover,B.CloudCover,Air);
    C.CloudDensity=FMath::Lerp(A.CloudDensity,B.CloudDensity,Air);
    C.Rain=RainStrength(Time);
    C.Wind=Climate.WindAt(Time);
    C.Gust=Climate.GustAt(Time);
    C.Swell=Climate.SwellAt(Time);
    C.Foam=FMath::Lerp(A.Foam,B.Foam,SkyT);
    C.Surf=FMath::Lerp(A.Surf,B.Surf,Climate.SeaBlend(Time));
    return C;
}

float AIsland::RainStrength(double Time) const
{
    Time=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),Time);
    if (Climate.RainEpoch<0.) return 0.f;
    return Coast::RainRamp(Climate.From.Rain,Climate.To.Rain,float((Time-Climate.RainEpoch)/Climate.RainSeconds));
}

bool AIsland::SetRainIntensity(float Amount)
{
    if (!HasAuthority() || !FMath::IsFinite(Amount)) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    const float Wet=GroundWetness(Now);
    const float Start=RainStrength(Now);
    Climate.RainEpoch=Now;
    Climate.RainSeconds=3.f;
    Climate.From.Rain=Start;
    Climate.To.Rain=FMath::Clamp(Amount,0.f,1.f);
    Climate.InitialWetness=Wet;
    Climate.EndWetness=Coast::SurfaceWater(Wet,Start,Climate.To.Rain,Climate.RainSeconds,Climate.RainSeconds);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_SHOWER start=%.3f target=%.3f wet=%.3f"),Start,Climate.To.Rain,Wet);
    return true;
}

float AIsland::RainAt(FVector WorldPosition,double ServerSeconds) const
{
    ServerSeconds=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),ServerSeconds);
    const float Rain=RainStrength(ServerSeconds);
    if (Rain<=0.f) return 0.f;
    const FVector2D Axis=WindVelocity.IsNearlyZero() ? FVector2D(1.,0.) : WindVelocity.GetSafeNormal();
    const FVector2D Position=FVector2D(WorldPosition-GetActorLocation())*.01;
    return Rain*Coast::Shower(float(Position|Axis),float(Position|FVector2D(-Axis.Y,Axis.X)),
        float(CloudTravelAt(ServerSeconds)*WindVelocity.Size()));
}

float AIsland::GroundWetness(double ServerSeconds) const
{
    ServerSeconds=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),ServerSeconds);
    if (Climate.RainEpoch<0.) return 0.f;
    const double Age=ServerSeconds-Climate.RainEpoch;
    if (Age>=Climate.RainSeconds)
        return float(Coast::SurfaceWater(Climate.EndWetness,Climate.To.Rain,Climate.To.Rain,
                                         Age-Climate.RainSeconds,Climate.RainSeconds));
    return float(Coast::SurfaceWater(Climate.InitialWetness,Climate.From.Rain,Climate.To.Rain,
                                     Age,Climate.RainSeconds));
}

double AIsland::CloudTravelAt(double Time) const
{
    Time=WildwoodStudio::Preview02ClimateTime(GetWorld(),HasAuthority(),Time);
    if (!HasFace()) return Time+.6*(WindMultiplier-1.)*ExposureAt(Time);
    const double Span=Climate.WindSeconds;
    const double Age=FMath::Max(0.,Time-Climate.WindEpoch);
    return Climate.CloudTravel + Age*Climate.From.Wind +
        (Climate.To.Wind-Climate.From.Wind)*Span*Coast::SmoothIntegral(Age/Span);
}

bool AIsland::SelectFace(int32 Slot)
{
    if (!HasAuthority() || !Faces.IsValidIndex(Slot) || !Sun.IsValid()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    FCoastTransition Next;
    Next.From=ClimateAt(Now);
    Next.To=Faces[Slot];
    Next.Epoch=Now;
    Next.Duration=FMath::Clamp(TransitionSeconds,1.f,180.f);
    Next.RainEpoch=Now;
    Next.RainSeconds=Next.Duration;
    Next.InitialWetness=GroundWetness(Now);
    Next.EndWetness=Coast::SurfaceWater(Next.InitialWetness,Next.From.Rain,Next.To.Rain,Next.Duration,Next.Duration);
    Next.WindEpoch=Now;
    Next.WindSeconds=.55f*Next.Duration;
    Next.CloudTravel=CloudTravelAt(Now);
    Next.Slot=Slot;
    static const bool Gold=FParse::Param(FCommandLine::Get(),TEXT("RadianceGold"));
    if (Gold && GetNetMode()==NM_Standalone && Ready && IsWildwood() && Recipe.ForestVersion==2 &&
        DayUsesTemperature && Sun->Mobility==EComponentMobility::Movable &&
        Sun->IsUsedAsAtmosphereSunLight() && Sun->GetAtmosphereSunLightIndex()==0)
        ForestGold.Select(Next,Next.To.Title==TEXT("Golden Coast"),WoodlandWarmth);
    else ForestGold.Reset();
    Climate=MoveTemp(Next);
    ForceNetUpdate();
    FaceSettled=false;
    UE_LOG(LogTemp,Display,TEXT("GENESIS_FACE selected=%d from=%.3f sea=%.3f"),Slot,Climate.From.Wind,Climate.From.Swell);
    return true;
}

float AIsland::FaceWindTarget() const
{
    return float(WindVelocity.Size())*Climate.To.Wind;
}

float AIsland::DefaultFaceWind() const
{
    return Faces.IsValidIndex(Climate.Slot) ? float(WindVelocity.Size())*Faces[Climate.Slot].Wind : 0.f;
}

bool AIsland::SetFaceWind(float MetresPerSecond)
{
    if (!HasAuthority() || !HasFace() || !FMath::IsFinite(MetresPerSecond)) return false;
    const float Base=float(WindVelocity.Size());
    if (Base<.001f) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    const float Current=ClimateAt(Now).Wind;
    Climate.CloudTravel=CloudTravelAt(Now);
    Climate.WindEpoch=Now;
    Climate.WindSeconds=FMath::Clamp(WindAdjustmentSeconds,.25f,30.f);
    Climate.From.Wind=Current;
    Climate.To.Wind=FMath::Clamp(MetresPerSecond/Base,0.f,4.f);
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("GENESIS_AIR from=%.3f target=%.3f swell=%.3f"),Current*Base,FaceWindTarget(),SwellAt(Now));
    return true;
}

void AIsland::ApplyFace(double Time)
{
    if (FaceSettled && LastFaceEpoch==Climate.Epoch) return;
    LastFaceEpoch=Climate.Epoch;
    const auto C=ClimateAt(Time);
    if (Sun.IsValid())
    {
        Sun->SetWorldRotation(FRotator(-C.Elevation,C.Yaw,0.));
        Sun->SetIntensity(C.Light*FMath::Square(1.f-C.Moon));
        if (AppliedWarmth>0.f)
        {
            Sun->SetUseTemperature(DayUsesTemperature);
            AppliedWarmth=0.f;
        }
        const bool ForestKey=Ready && IsWildwood() && Recipe.ForestVersion==2 &&
            DayUsesTemperature && Sun->bUseTemperature && GetNetMode()==NM_Standalone;
        Sun->SetTemperature(ForestKey ? ForestGold.Kelvin(Time,C.Kelvin,C.Rain,C.Moon) : C.Kelvin);
    }
    ApplyNight(C.Moon);
    if (Fill.IsValid()) Fill->SetIntensity(DayFill*C.Sky);
    if (Mist.IsValid())
    {
        Mist->SetFogDensity(C.Fog);
        Mist->SetFogHeightFalloff(C.Falloff);
        Mist->SetStartDistance(C.StartCm);
    }
    if (CloudSurface)
    {
        CloudSurface->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),C.CloudCover);
        CloudSurface->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),C.CloudDensity);
    }
    if (Water) Water->SetScalarParameterValue(TEXT("FoamStrength"),C.Foam);
    for (UMaterialInstanceDynamic* Mid : WindSurfaces) Mid->SetScalarParameterValue(TEXT("GustGain"),C.Gust);
    FaceSettled=Time>=Climate.Epoch+1.8*Climate.Duration;
    if (FaceSettled) UE_LOG(LogTemp,Display,TEXT("GENESIS_FACE settled=%d air=%.3f swell=%.3f"),Climate.Slot,C.Wind,C.Swell);
}
