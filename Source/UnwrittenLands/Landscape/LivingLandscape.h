#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Engine/DataAsset.h"
#include "LivingLandscape.generated.h"

class AIsland;
namespace Verdant::Zephyr::TrunkAir { struct Borrow; }
class UStaticMesh;
class UMaterialInstanceDynamic;

// One native palette, referenced as a unit by the visual layer. Keep tree
// bases, flexibility and bounds compatible with the stock trunk and wind.
UCLASS(BlueprintType)
class UWindwardPlanting : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Woodland")
    TMap<FName,TObjectPtr<UStaticMesh>> Species;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Woodland", meta=(ClampMin="0",ClampMax="1.5"))
    float ClumpCover=1.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Woodland", meta=(ClampMin="0",ClampMax="1.5"))
    float RiverMist=1.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Woodland", meta=(ClampMin="0",ClampMax="1"))
    float LeafResponse=1.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Woodland", meta=(ClampMin="0",ClampMax="1"))
    float RainDarkening=1.f;
};

struct FWindwardStand;

// Visual layer only. The original island and its HISM bodies remain authoritative.
UCLASS(Config=Game)
class ULivingLandscape : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    UPROPERTY(Config)
    bool bEnabled = false;

    // Ordinary ground planting keeps the entire original canopy, including
    // its rendering, weather response, tree indices and physical bodies.
    UPROPERTY(Config)
    bool bReplaceCanopy = false;

    // Optional motion only. Keep the authored base if the derivative is absent.
    UPROPERTY(Config)
    bool bWoodlandBrush=false;

    // Independently reversible layers on the surveyed original Windward.
    UPROPERTY(Config)
    bool bValleyRock=false;
    UPROPERTY(Config)
    bool bValleyPlants=false;
    UPROPERTY(Config)
    bool bValleySpruce=false;
    UPROPERTY(Config)
    bool bValleyMaterials=false;
    UPROPERTY(Config)
    bool bValleyWalk=false;
    UPROPERTY(Config)
    bool bValleyLedge=false;
    // Each addition can be withdrawn independently. The trail and original
    // Windward surface guards still apply before any instance is allocated.
    UPROPERTY(Config)
    bool bValleyBanks=false;
    UPROPERTY(Config)
    bool bValleyMeadow=false;
    UPROPERTY(Config)
    bool bValleyRoots=false;
    // Extend the fitted spruce forms to supported trees across Windward.
    UPROPERTY(Config)
    bool bValleyForest=false;
    // Solo Cove only. Keep each visual change independent of placement and saves.
    UPROPERTY(Config)
    bool bCoveCrowns=false;
    // Vary maple and birch display meshes on Birch Strand and Amber Bluff.
    UPROPERTY(Config)
    bool bCoveVariety=false;
    UPROPERTY(Config)
    bool bCoveFracture=false;
    UPROPERTY(Config)
    bool bValleyBedrock=false;
    UPROPERTY(Config)
    bool bValleyOutcrop=false;

    // An optional second native palette. Keep the stock authoring default
    // when unset. The cooked directory remains under Core's control.
    UPROPERTY(Config, meta=(AllowedClasses="/Script/UnwrittenLands.WindwardPlanting"))
    FSoftObjectPath Planting;

    // Decorative offshore scenery stays outside normal and boat sessions
    // until the authority, both peers and movement agree on its shapes.
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Tick(float DeltaTime) override;
    virtual void Deinitialize() override;
    // Retire transient displays and their additional query bodies before
    // placing a walker in another world on the same island actor.
    void ReleaseIsland(const AIsland& Island);
    // Unset while the deferred physical layer is still being prepared.
    void CancelCoveBodies(const AIsland& Island);
    TOptional<bool> CoveBodies(const AIsland& Island) const;
    virtual TStatId GetStatId() const override;
    // Call only from local Record with the actual camera. Each query returns
    // one observed feature, never a list of undiscovered positions.
    void ContactSurfaces(const AIsland& Island,UMaterialInstanceDynamic* (&Out)[3]) const;
#if WITH_EDITOR
    // Review only. Match a direct visibility ray or a blocking canoe root
    // sweep to the registered log. Never supplies a shelter or load grant.
    void ObserveFallenHit(const AIsland& Island,const FHitResult& Hit,FGuid Craft) const;
    bool PendingArch(const AIsland& Island,uint64 Event,uint64 Parent,uint32 Resident) const;
    bool PineFoot(AIsland& Island,APlayerController& PC) const;
    bool StormView(AIsland& Island,bool Positive,FVector& EyeCm,FVector& TargetCm) const;
    bool StormAir(AIsland& Island,const FVector& EyeM,Verdant::Zephyr::TrunkAir::Borrow& Out) const;
#endif
    bool ObserveGrove(const FVector& Eye,const FVector& Forward,uint64& StableKey) const;
    bool ObserveArch(const FVector& Eye,const FVector& Forward,uint64& StableKey) const;
private:
    bool ReadyToObserve() const;
    int ReviewFrame=0, ReviewAfterSwap=0;
    TSharedPtr<FWindwardStand> Stand;
    double RetryAt=0.;
};
