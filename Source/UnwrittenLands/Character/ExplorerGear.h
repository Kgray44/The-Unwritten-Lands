#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ExplorerGear.generated.h"

enum class EVisibilityBasedAnimTickOption : uint8;
class AIsland;
class UExplorerWardrobe;
class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// Cosmetic follower. Always optional. No inventory, pawn collision or network tick.
UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerGear : public UActorComponent
{
    GENERATED_BODY()

public:
    UExplorerGear();

    UPROPERTY(EditDefaultsOnly, Category="Trail pack")
    TObjectPtr<UStaticMesh> PackMesh;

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
    FVector StrapOffset = FVector::ZeroVector;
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
    void ReleaseNearBody();
    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInterface>> PreviousMaterials;
    TWeakObjectPtr<UExplorerWardrobe> Wardrobe;
    TWeakObjectPtr<AIsland> Island;
    double LastSample = -1.;
    FGuid SampleWorld;
};
