#pragma once

#include "CoreMinimal.h"
#include "CoastClimate.generated.h"

// Wind scales the island's authored horizontal vector. Sky and surf scale
// their authored strengths. Cloud cover is the signed engine material input.
USTRUCT(BlueprintType)
struct FCoastClimate
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile")
    FString Title;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="-18",ClampMax="80"))
    float Elevation = 9.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="-180",ClampMax="180"))
    float Yaw = 157.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="100"))
    float Light = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="1"))
    float Moon = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="2000",ClampMax="10000"))
    float Kelvin = 5300.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="4"))
    float Sky = 1.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="0.1"))
    float Fog = 0.009f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0.01",ClampMax="2"))
    float Falloff = 0.2464f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="50000"))
    float StartCm = 1200.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="-2",ClampMax="2"))
    float CloudCover = -0.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="1"))
    float CloudDensity = 0.008f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="1"))
    float Rain = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="4"))
    float Wind = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="1"))
    float Gust = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="2"))
    float Swell = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="2"))
    float Foam = 0.91f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Profile", meta=(ClampMin="0",ClampMax="2"))
    float Surf = 1.f;
};

// Replicate a snapshot and destination once per host selection. No per-tick
// material, fog or camera properties cross the network.
USTRUCT()
struct FCoastTransition
{
    GENERATED_BODY()
    UPROPERTY()
    FCoastClimate From;
    UPROPERTY()
    FCoastClimate To;
    UPROPERTY()
    double Epoch = 0.;
    // Water retained on the ground survives an interrupted transition.
    UPROPERTY()
    double InitialWetness = 0.;
    UPROPERTY()
    double EndWetness = 0.;
    UPROPERTY()
    double RainEpoch = -1.;
    UPROPERTY()
    float RainSeconds = 3.f;
    // Wind can be retargeted without restarting the light, fog or sea.
    UPROPERTY()
    double WindEpoch = 0.;
    UPROPERTY()
    float WindSeconds = 5.5f;
    UPROPERTY()
    double CloudTravel = 0.;
    UPROPERTY()
    float Duration = 10.f;
    UPROPERTY()
    int32 Slot = INDEX_NONE;

    // A crest query only needs the scalar response, not a profile copy.
    float WindAt(double Time) const
    {
        return FMath::Lerp(From.Wind,To.Wind,FMath::SmoothStep(0.f,1.f,float((Time-WindEpoch)/WindSeconds)));
    }
    float SeaBlend(double Time) const
    {
        return FMath::SmoothStep(0.f,1.8f,float((Time-Epoch)/Duration));
    }
    float SwellAt(double Time) const
    {
        return FMath::Lerp(From.Swell,To.Swell,SeaBlend(Time));
    }
    float GustAt(double Time) const
    {
        return FMath::Lerp(From.Gust,To.Gust,FMath::SmoothStep(0.f,.55f,float((Time-Epoch)/Duration)));
    }
};
