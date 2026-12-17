#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "ExplorerFraming.generated.h"

USTRUCT(BlueprintType)
struct FExplorerFrame
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="View")
    float ArmLength = 325.f;
    UPROPERTY(BlueprintReadOnly, Category="View")
    FVector SocketOffset = FVector::ZeroVector;
};

// Preview values belong to one local player. Core owns the collision probe,
// the camera mode, first-person mesh visibility and both lens settings.
UCLASS()
class UExplorerFraming : public ULocalPlayerSubsystem
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category="View")
    void PreviewFraming(float DistanceCm, float ShoulderCm, bool bReduceMotion);

    UFUNCTION(BlueprintPure, Category="View")
    void CurrentFraming(float DefaultDistanceCm, float& DistanceCm, float& ShoulderCm, bool& bReduceMotion) const;

    UFUNCTION(BlueprintCallable, Category="View")
    void ResetFraming();

    // Ask once after processing local input, before the spring arm ticks.
    // Pass the original offset saved at possession, never last frame's output.
    UFUNCTION(BlueprintCallable, Category="View")
    FExplorerFrame Follow(APawn* Walker, float OriginalDistance, FVector OriginalSocket,
                          bool bFirstPerson, float Delta);

private:
    TWeakObjectPtr<APawn> PreviousPawn;
    FExplorerFrame Frame;
    float Distance = 0.f;
    float Shoulder = 0.f;
    bool bReduced = false;
    bool bWasFirst = false;
};
