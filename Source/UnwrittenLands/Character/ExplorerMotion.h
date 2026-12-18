#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ExplorerDynamics.h"
#include "ExplorerMotion.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FExplorerFootPlant, bool, bLeft, FVector, Position);

UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerMotion : public UActorComponent
{
    GENERATED_BODY()
public:
    UExplorerMotion();

    UPROPERTY(EditDefaultsOnly, Category="Stride")
    bool bMatchSprint = true;
    UPROPERTY(EditDefaultsOnly, Category="Stride")
    bool bFitNearStride = true;
    UPROPERTY(EditDefaultsOnly, Category="Stride", meta=(ClampMin="100", ClampMax="900"))
    float JogSpeed = 500.f;
    // Allow per-character cadence tuning in an editor play session.
    UPROPERTY(EditAnywhere, Category="Stride", meta=(ClampMin="1", ClampMax="1.35"))
    float MaxRate = 1.18f;
    // Cosmetic contact only. Never alter the floor, IK targets or input.
    UPROPERTY(EditAnywhere, Category="Stride", meta=(ClampMin="3", ClampMax="7", Units="cm"))
    float SprintContactCm = 3.15f;

    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float Forward = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float Right = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float Vertical = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float Speed = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float SlopeDegrees = 0.f;
    UPROPERTY(EditDefaultsOnly, Category="Stride", meta=(ClampMin="0", ClampMax="1"))
    float BalanceAmount = .8f;
    // Release the grip on the forward swing of an empty hand.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stride", meta=(ClampMin="0", ClampMax="1"))
    float FingerEase = 0.f;
    float HandRelease = 0.f;
    // Cosmetic only. Keep the authored motion outside confirmed support.
    UPROPERTY(EditAnywhere, Category="Footing")
    bool bPlantFeet = true;
    UPROPERTY(EditAnywhere, Category="Footing", meta=(ClampMin="0", ClampMax="10", Units="cm"))
    float MaxFootLockCm = 8.f;
    // Historical resting-only comparison for Hill boots.
    UPROPERTY(EditDefaultsOnly, Category="Footing")
    bool bFitStandingBoots = false;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    int32 SoleChecks = 0;
    // Cumulative left/right counts for editor and motion reviews. These
    // are independent of the step events consumed by audio and gear.
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    FIntPoint BootProbes = FIntPoint::ZeroValue;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Footing")
    FIntPoint BootPlants = FIntPoint::ZeroValue;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float TorsoPitch = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    float TorsoRoll = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    bool bGrounded = false;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    bool bAccelerating = false;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    int32 Contacts = 0;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    int32 SupportChecks = 0;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    FVector LastSupport = FVector::ZeroVector;
    bool LastPlantLeft = false;
    UPROPERTY(BlueprintReadOnly, Category="Motion")
    FVector LastSupportNormal = FVector::UpVector;
    UPROPERTY(BlueprintAssignable, Category="Motion")
    FExplorerFootPlant OnFootPlant;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;

private:
    TWeakObjectPtr<USkeletalMeshComponent> Mesh;
    TWeakObjectPtr<class UExplorerGear> LocalGear;
    ExplorerDynamics::FFootPlant LeftPlant, RightPlant;
    ExplorerDynamics::FBalance Balance;
    FVector PreviousVelocity = FVector::ZeroVector;
    bool bScaled = false;
    float AppliedRate = 1.f;
    float NearReturnTime = 0.f;
};
