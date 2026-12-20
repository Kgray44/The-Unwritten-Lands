#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "ExplorerPresence.generated.h"

class ACharacter;
class APlayerController;
class USpringArmComponent;
class UExplorerGear;

// Only attached by the editor trial. Supplies the first-person fitting for
// the existing V action. No camera, possession or input mapping of its own.
UCLASS(Transient)
class UExplorerEyesTrial : public UActorComponent
{
    GENERATED_BODY()
public:
    UExplorerEyesTrial();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    void SetPortrait(bool bEnable, bool bDetail = false);
    float PortraitDistanceCm() const;
    void PreviewCamera(float DistanceCm, float ShoulderCm, bool bSteady);
    void RestoreCamera();
private:
    TWeakObjectPtr<APlayerController> CameraOwner;
    FVector BaseSocket = FVector::ZeroVector;
    FVector LastSocket = FVector::ZeroVector;
    float BaseArm = 0.f;
    float LastArm = 0.f;
    TWeakObjectPtr<APlayerController> PortraitOwner;
    FRotator OriginalLook = FRotator::ZeroRotator;
    FVector OriginalSocket = FVector::ZeroVector;
    float OriginalArm = 0.f;
    float PortraitArm = 0.f;
    FVector PortraitSocket = FVector::ZeroVector;
    TWeakObjectPtr<USpringArmComponent> Boom;
    TWeakObjectPtr<UExplorerGear> Gear;
};

// Identical defaults on authority, autonomous and simulated copies. The Horizon
// controller still owns speed limits and sprint requests.
USTRUCT(BlueprintType)
struct FExplorerResponse
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement", meta=(ClampMin="500", ClampMax="6000"))
    float Acceleration = 2850.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement", meta=(ClampMin="500", ClampMax="6000"))
    float Deceleration = 2400.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0", ClampMax="20"))
    float SteeringFriction = 9.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0", ClampMax="20"))
    float BrakingDrag = 7.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement", meta=(ClampMin="90", ClampMax="1080"))
    float TurnDegreesPerSecond = 640.f;
};

UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerPresence : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Embodiment")
    FExplorerResponse Response;

    // Optional alternative to adding the component to a pawn Blueprint.
    static UExplorerPresence* Install(ACharacter* Walker);
    double Lowering(bool bCrouched, double Now);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UFUNCTION()
    void ModeChanged(ACharacter* Walker, EMovementMode Previous, uint8 PreviousCustom);
    void SetGroundResponse(ACharacter* Walker, bool bGrounded);

    double PostureTime = -1.;
    double PosturePhase = 0.;
    FExplorerResponse PreviousResponse;
    float PreviousFactor = 1.f;
    bool bPreviousSeparate = false;
    bool bApplied = false;
};

// Opt-in test adapter. No edits to the parent Blueprint, map or controller.
// Core can add ExplorerPresence to a game-owned child of the template pawn.
UCLASS()
class UEmbodimentTrial : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void OnWorldBeginPlay(UWorld& World) override;
private:
    void ObservePawn(APawn* Pawn);
    FDelegateHandle PawnStarted;
};
