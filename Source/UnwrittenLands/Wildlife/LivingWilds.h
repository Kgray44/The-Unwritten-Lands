#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataAsset.h"
#include "Subsystems/WorldSubsystem.h"
#include "LivingWilds.generated.h"

class AIsland;
class UProceduralMeshComponent;
class USoundBase;
class UAudioComponent;
class UMaterialInterface;
struct FWildPresentation;

// Presentation only. Changing a feather tint or song cannot move the
// authority's habitat or give one observer a different animal identity.
USTRUCT(BlueprintType)
struct FWildMarkings
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,Category="Appearance")
    FLinearColor Tint=FLinearColor::White;
    UPROPERTY(EditAnywhere,Category="Appearance",meta=(ClampMin=".8",ClampMax="1.2"))
    float BeatRate=1.f;
    UPROPERTY(EditAnywhere,Category="Sound",meta=(ClampMin="0",ClampMax="1"))
    float CallGain=.5f;
    UPROPERTY(EditAnywhere,Category="Sound")
    TObjectPtr<USoundBase> Song=nullptr;
};

UCLASS(BlueprintType)
class UWildlifePalette : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere,Category="Surface")
    TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY(EditAnywhere,Category="Species")
    TMap<FName,FWildMarkings> Species;
};

// Internal authority view for Performance, independent of local photographs.
// All distances in cm. Clock is server seconds, not a promised contact horizon.
struct FWildRegion
{
    FGuid Id,World;
    uint32 Terrain=0,Serial=0;
    FVector Center=FVector::ZeroVector;
    double RadiusCm=0.,Clock=0.,HearingCm=0.;
    bool bCovered=false,bAlarm=false;
    int32 Members=0;
};

struct FWildSubject
{
    FGuid World;
    uint32 Id;
    FName Species;
    FVector Center;
    float RadiusCm;
};

// A short-lived local view, never a discovery list or a list of hidden populations.
UCLASS()
class UWildlifeWorld : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    TConstArrayView<FWildSubject> Subjects() const;
    bool Observe(FVector Eye,FVector Direction,FWildSubject& Out) const;
private:
    friend class ALivingWilds;
    TWeakObjectPtr<AIsland> Source;
    TArray<FWildSubject> Presented;
};

USTRUCT()
struct FWildSite
{
    GENERATED_BODY()
    UPROPERTY() uint32 Key=0;
    UPROPERTY() uint32 Serial=1;
    UPROPERTY() uint8 Kind=0;
    UPROPERTY() FVector Origin=FVector::ZeroVector;
    UPROPERTY() FVector Forward=FVector::ForwardVector;
    UPROPERTY() float Shelter=0;
    UPROPERTY() double AlarmEpoch=-60.;
    UPROPERTY() float Initial=0.f;
    UPROPERTY() float Turn=0.f;
    UPROPERTY() float Refuge=0.f;
    UPROPERTY() bool bAlarm=false;
    double Alarm(double Time) const;
};

USTRUCT()
struct FWildCensus
{
    GENERATED_BODY()
    UPROPERTY() FGuid World;
    UPROPERTY() uint32 Terrain=0;
    UPROPERTY() int32 Revision=0;
    UPROPERTY() int32 Recipe=0;
    UPROPERTY() TArray<FWildSite> Sites;
};

// One island-scoped host census. Only habitat and disturbance transitions
// replicate. Loading a different world invalidates every view and audio cache.
UCLASS(NotPlaceable,Transient)
class ALivingWilds : public AActor
{
    GENERATED_BODY()
public:
    ALivingWilds();
    bool ReadRegions(TArray<FWildRegion>& Out) const;
#if WITH_EDITOR
    // Private unattended review only. Shipping observations use the local view.
    UFUNCTION(BlueprintCallable,Category="Wildlife|Review")
    TArray<FVector> ReviewSites(int32 Kind) const;
    UFUNCTION(BlueprintCallable,Category="Wildlife|Review")
    int64 ReviewCensus() const;
#endif
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditDefaultsOnly,Category="Wildlife")
    TObjectPtr<UWildlifePalette> Palette;
private:
    UPROPERTY(Replicated) FWildCensus Census;
    UPROPERTY(Transient) TObjectPtr<AIsland> Island;
    FGuid DisplayWorld;
    TSharedPtr<FWildPresentation> Presentation;
    double NextSense=0.;
    void Survey(double Now);
    void Sense(double Now);
    void Draw(double Now);
    void Release();
};
