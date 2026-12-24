#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ExplorerFoot.h"
#include "ExplorerGear.generated.h"

enum class EVisibilityBasedAnimTickOption : uint8;
class AIsland;
class ACharacter;
class UExplorerWardrobe;
class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// Updated directly before the motion component broadcasts OnFootPlant.
// PhysicalSurface is the project's EPhysicalSurface index (0 is default).
USTRUCT(BlueprintType)
struct FExplorerFooting
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Footing")
    bool bLeft = false;
    UPROPERTY(BlueprintReadOnly, Category="Footing")
    uint8 PhysicalSurface = 0;
    UPROPERTY(BlueprintReadOnly, Category="Footing")
    bool bHasEnvironment = false;
    UPROPERTY(BlueprintReadOnly, Category="Footing")
    bool bCreek = false;
    UPROPERTY(BlueprintReadOnly, Category="Footing")
    double ServerSeconds = -1.;
    UPROPERTY(BlueprintReadOnly, Category="Footing")
    float GroundWetness = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Footing")
    float WaterDepthCm = 0.f;
};

// Cosmetic follower. Always optional. No inventory, pawn collision or network tick.
UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerGear : public UActorComponent
{
    GENERATED_BODY()

public:
    UExplorerGear();

    UPROPERTY(EditDefaultsOnly, Category="Trail pack")
    TObjectPtr<UStaticMesh> PackMesh;

    // Apply only an already validated presentation on this instance.
    // Inventory, authority, replication and preview rollback stay with the caller.
    UFUNCTION(BlueprintCallable, Category="Trail pack")
    bool SetTrailPack(bool bEquipped);

    UPROPERTY(EditDefaultsOnly, Category="Trail pack")
    FVector ClothedPackCentre = FVector(-26.5, 0., 33.);

    // Explicit opt-in for the High template's scale and reference pose only.
    UPROPERTY(EditDefaultsOnly, Category="Fabric")
    TObjectPtr<UMaterialInterface> LayerMaterial;

    // Optional masked material for the owner's first-person view. No new animation graph.
    UPROPERTY(EditDefaultsOnly, Category="Fabric")
    TObjectPtr<UMaterialInterface> NearMaterial;

    // Forward reach inside the template capsule. Leave enough room for
    // a leaning coat front between the viewpoint and the shoulder line.
    UPROPERTY(EditDefaultsOnly, Category="View", meta=(ClampMin="0", ClampMax="32"))
    float EyeLead = 30.f;

    // Called after the controller has set the original mesh's owner visibility.
    bool ShowNearBody(bool bFirstPerson);
    void Cover(UExplorerWardrobe* Outfit);
    void RecordPlant(bool bLeft, const FHitResult& Sole);

    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    FExplorerFooting LastFooting;
    UPROPERTY(EditAnywhere, Category="Footing")
    bool bWetBootsOnPlant = true;
    UPROPERTY(EditAnywhere, Category="Footing", meta=(EditCondition="bWetBootsOnPlant"))
    bool bResolveBootStance = true;
    // Maximum sampled depth per foot, in cm. Negative for capsule fallback.
    UFUNCTION(BlueprintPure, Category="Footing")
    FVector2D GetBootSupportDepthCm() const { return FVector2D(Stance.Left, Stance.Right); }
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    int32 BootSupportChecks = 0;
    // Track water on the existing exposure clock between terrain checks.
    UPROPERTY(EditAnywhere, Category="Footing", meta=(EditCondition="bResolveBootStance"))
    bool bFollowBootWater = true;
    // Authored for Hill boots. Disable or adjust the reference point for
    // another garment. The other heel mirrors X in the +Y bind pose.
    UPROPERTY(EditDefaultsOnly, Category="Footing")
    bool bSampleBootHeels = false;
    UPROPERTY(EditDefaultsOnly, Category="Footing", meta=(EditCondition="bSampleBootHeels"))
    FVector LeftHeelCm = FVector(14.2,-3.04,-.04);
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    FVector2D HeelDepthCm = FVector2D(-1.,-1.);
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    int32 HeelSupportChecks = 0;
    UFUNCTION(BlueprintPure, Category="Footing")
    FVector GetBootHeelPoint(bool bLeft) const
    {
        const int32 Index=bLeft ? 0 : 1;
        return HeelDepthCm[Index]>=0. ? StandingHeels[Index] : FVector::ZeroVector;
    }
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    int32 BootWaterSamples = 0;
    // Valid only while GetBootSupportDepthCm returns two nonnegative values.
    UFUNCTION(BlueprintPure, Category="Footing")
    FVector GetBootSupportPoint(bool bLeft) const
    {
        return Stance.Left >= 0. && Stance.Right >= 0. ?
            StandingSupports[bLeft ? 0 : 1] : FVector::ZeroVector;
    }

    UPROPERTY(BlueprintReadOnly, Transient, Category="Fabric")
    TObjectPtr<USkeletalMeshComponent> NearBody;

    UPROPERTY(EditDefaultsOnly, Category="Trail pack")
    FName Attachment = TEXT("spine_03");

    // In character space at the reference pose (capsule centre is zero).
    UPROPERTY(EditDefaultsOnly, Category="Trail pack")
    FVector PackCentre = FVector(-19., 0., 40.);

    UPROPERTY(EditDefaultsOnly, Category="Fabric", meta=(ClampMin="0", ClampMax="1"))
    float Uptake = .16f;
    UPROPERTY(EditDefaultsOnly, Category="Fabric", meta=(ClampMin="0", ClampMax="1"))
    float Drying = .02f;

    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    float FabricWetness = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    float BootWetness = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    float LeftBootWetness = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    float RightBootWetness = 0.f;
    // X is the left boot and Y the right, in centimetres above the sole.
    UPROPERTY(BlueprintReadOnly, Transient, Category="Fabric")
    FVector2D BootWaterlineCm = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    FVector StrapOffset = FVector::ZeroVector;
    FVector StrapAirTarget=FVector::ZeroVector;
    double LastStrapAirTime=-1.;
    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    bool bWaterContact = false;
    UPROPERTY(BlueprintReadOnly, Category="Fabric")
    bool bHasSample = false;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Trail pack")
    TObjectPtr<UStaticMeshComponent> Pack;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Cloth;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Layers;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> NearLayers;
    TWeakObjectPtr<AController> NearOwner;
    TWeakObjectPtr<USkeletalMeshComponent> PoseSource;
    EVisibilityBasedAnimTickOption PreviousEvaluation{};
    bool PreviousHiddenShadow=false;
    void ReleaseNearBody();
    bool MountTrailPack(UStaticMesh* Item, const FVector& Centre);
    void RemoveTrailPack();
    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInterface>> PreviousMaterials;
    TWeakObjectPtr<UExplorerWardrobe> Wardrobe;
    TWeakObjectPtr<AIsland> Island;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing", meta=(AllowPrivateAccess="true"))
    double LastSample = -1.;
    FGuid SampleWorld;
    ExplorerDynamics::FBootPair PendingBoot;
    ExplorerDynamics::FWetLine Waterline;
    ExplorerDynamics::FBootStance Stance;
    FVector StandingSupports[2] = {FVector::ZeroVector,FVector::ZeroVector};
    FVector StandingHeels[2] = {FVector::ZeroVector,FVector::ZeroVector};
    double HeelFloorZ[2]{};
    bool HeelMoving[2]{};
    double SampleHeel(ACharacter& Walker, USkeletalMeshComponent& Body,
                      int32 Side, double Now, bool Probe, bool& Dynamic);
    FVector ProbeOrigin = FVector::ZeroVector;
    double ProbeYaw = 0.;
    void SampleStandingBoots(ACharacter& Walker, USkeletalMeshComponent& Body,
                             double Now, double Depth, double Feet);
};
