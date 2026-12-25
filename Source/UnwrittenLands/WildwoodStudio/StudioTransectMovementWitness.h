#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "StudioTransectMovementWitness.generated.h"
class ACharacter;
// Exists only when the isolated Development diagnostic instantiates it; normal movement is untouched.
UCLASS()
class UStudioTransectMovementWitness : public UObject
{
    GENERATED_BODY()
public:
    bool Begin(ACharacter& Character);
    void End();
    bool ReadCurrent(FString& Why) const;
    void LockCapture();
    void UnlockCapture(){CaptureLocked=false;}
    double TravelM()const{return TotalM;}
    uint64 Events()const{return OwnerEvents;}
    double MaximumSimSeconds()const{return MaxSimSeconds;}
    double MaximumMoveM()const{return MaxMoveM;}
    double CaptureDriftM()const{return MaxCaptureDriftM;}
private:
    UFUNCTION() void Observe(float DeltaSeconds,FVector OldLocation,FVector OldVelocity);
    TWeakObjectPtr<ACharacter> Walker;
    FVector PreviousEnd=FVector::ZeroVector,CaptureAnchor=FVector::ZeroVector;
    FString Failure;
    bool CaptureLocked=false;
    double TotalM=0.,MaxSimSeconds=0.,MaxMoveM=0.,MaxCaptureDriftM=0.;uint64 OwnerEvents=0;
};
