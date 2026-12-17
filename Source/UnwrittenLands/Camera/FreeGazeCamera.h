#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "GazeMotion.h"
#include "FreeGazeCamera.generated.h"

class ACharacter;
class UFreeGazeCamera;
class USpringArmComponent;

struct FGazeToken
{
    TWeakObjectPtr<UFreeGazeCamera> Camera;
    uint64 Generation = 0;
};

// Relative to the stabilized eye, in local view axes. Photographic calculations
// stay with equipment. Optional focus uses centimetres. EV is additive to daylight.
struct FGazeRequest
{
    FVector EyeOffset = FVector::ZeroVector;
    float HorizontalFov = 50.f;
    TOptional<float> FocusCm, FStop, ExposureEV, SensorMm, Kelvin;
    FIntPoint OutputPixels = FIntPoint::ZeroValue;
    bool Valid() const;
};

enum class EGazePhase : uint8 { Rejected, Accepted, Ready };

struct FGazeView
{
    FVector Location = FVector::ZeroVector;
    FRotator Rotation = FRotator::ZeroRotator;
    float HorizontalFov = 0.f;
    uint64 Frame = 0;
    bool bObstructed = false;
};

// No world scan, pawn replacement or camera actor. Keep stock when the flag is absent.
UCLASS()
class UFreeGazeLocal : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void PlayerControllerChanged(APlayerController* PC) override;
    virtual void Deinitialize() override;
private:
    TWeakObjectPtr<class APlayerCameraManager> Manager;
};

UCLASS()
class UFreeGazeCamera : public UCameraModifier
{
    GENERATED_BODY()
public:
    UFreeGazeCamera(const FObjectInitializer& Init);
    static UFreeGazeCamera* Find(APlayerController* PC);
    EGazePhase Request(UActorComponent* Owner, const FGazeRequest& Spec, FGazeToken& Out);
    bool Update(UActorComponent* Owner, FGazeToken Token, const FGazeRequest& Spec);
    EGazePhase Observe(UActorComponent* Owner, FGazeToken Token, FGazeView& Out) const;
    bool Release(UActorComponent* Owner, FGazeToken Token);
    void Discontinuity();
    virtual bool ProcessViewRotation(AActor* Target, float Dt, FRotator& Rotation, FRotator& Delta) override;
    virtual bool ModifyCamera(float Dt, FMinimalViewInfo& View) override;

    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="-55",ClampMax="55"))
    float ShoulderCm = 22.f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="65"))
    float PivotHeightCm = 38.f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="80"))
    float HorizontalRate = 22.f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="80"))
    float VerticalRate = 14.f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="80"))
    float RecoveryRate = 12.f;

private:
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<USpringArmComponent> Arm;
    TWeakObjectPtr<UActorComponent> Instrument;
    uint64 Generation = 0;
    FGazeRequest Optics;
    FGazeView Last;
    bool bReady = false;
    FVector Previous = FVector::ZeroVector, Offset = FVector::ZeroVector;
    FRotator Orbit = FRotator::ZeroRotator;
    double Distance = 0.;
    bool bHeld = false;
    bool bReset = true;
    FreeGaze::FClearance Clearance;
    bool Matches(UActorComponent* Owner, FGazeToken Token) const;
    ACharacter* ActiveWalker() const;
    void Cancel();
    void Present(bool bNear);
    bool bPresentation = false;
};
