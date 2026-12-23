#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "GazeMotion.h"
#include "GazeOptions.h"
#include "GazeSeat.h"
#include "GazeSightline.h"
#include "FreeGazeCamera.generated.h"

class ACharacter;
class AWayfinderHUD;
class UFreeGazeCamera;
class USpringArmComponent;
namespace FreeGaze { struct FViewPair; }

struct FGazeToken
{
    TWeakObjectPtr<UFreeGazeCamera> Camera;
    uint64 Generation = 0;
};

// A transient local look diversion. This never grants optical ownership.
struct FGazeOverlayToken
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
    bool operator==(const FGazeRequest&) const = default;
};

// Numeric view state only. No component, ownership token or capture state
// is retained when a different lens is picked up during a return.
struct FGazeLensSample
{
    FVector EyeOffset = FVector::ZeroVector;
    float HorizontalFov = 50.f;
    FreeGaze::FLensField FocusCm, FStop, ExposureEV, SensorMm, Kelvin;
    bool operator==(const FGazeLensSample&) const = default;
    static FGazeLensSample From(const FGazeRequest& Request);
    static FGazeLensSample Mix(const FGazeLensSample& A, const FGazeLensSample& B, double T);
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

// Game-thread hints for Living Lens. Use the existing render view for
// actual culling. These samples carry no authority or streaming ownership.
struct FGazeIntent
{
    FGazeView Current, Predicted;
    FVector Destination = FVector::ZeroVector;
    FVector2D OrbitDegreesPerSecond = FVector2D::ZeroVector;
    FIntPoint OutputPixels = FIntPoint::ZeroValue;
    float EyeWeight = 0.f;
    bool bTowardEye = false, bEquipment = false, bCut = false;
};

// No world scan, pawn replacement or camera actor. Follow Core's launch mode.
UCLASS()
class UFreeGazeLocal : public ULocalPlayerSubsystem
{
    GENERATED_BODY()
public:
    static bool TrialEnabled();
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void PlayerControllerChanged(APlayerController* PC) override;
    virtual void Deinitialize() override;
private:
    TWeakObjectPtr<class APlayerCameraManager> Manager;
    void PawnChanged(APawn* NewPawn);
    friend class UFreeGazeCamera;
    FGazeSightline Sightline;
    TWeakObjectPtr<UGameInstance> ObservedGame;
    void LocalPlayerAdded(ULocalPlayer* Player);
};

UCLASS()
class UFreeGazeCamera : public UCameraModifier
{
    GENERATED_BODY()
public:
    UFreeGazeCamera(const FObjectInitializer& Init);
    static UFreeGazeCamera* Find(APlayerController* PC);
    bool HasOpticalBlend() const { return Raise.Weight()>0.; }
    EGazePhase Request(UActorComponent* Owner, const FGazeRequest& Spec, FGazeToken& Out);
    bool Update(UActorComponent* Owner, FGazeToken Token, const FGazeRequest& Spec);
    EGazePhase Observe(UActorComponent* Owner, FGazeToken Token, FGazeView& Out) const;
    bool Release(UActorComponent* Owner, FGazeToken Token);
    // Local and all-or-nothing. Wayfinder owns persistence and Apply/Cancel.
    bool ApplyOptions(const FreeGaze::FCameraOptions& Options);
    // Acquire before taking focus. Recheck before acting. Release on every
    // exit, including cancellation. The HUD retains Slate and cursor custody.
    FGazeOverlayToken BeginOverlay(AWayfinderHUD* HUD);
    bool HasOverlay(AWayfinderHUD* HUD, FGazeOverlayToken Token);
    bool EndOverlay(AWayfinderHUD* HUD, FGazeOverlayToken Token);
    void BeginModal();
    // One weak, local preview while the book owns focus. False keeps the swept travel camera.
    TDelegate<bool(ACharacter*, FMinimalViewInfo&)> InspectModal;
    void Discontinuity();
    // One local pose provider, independent of the exclusive optical token.
    // Submit before the camera each frame. On exit stop submitting.
    UFUNCTION(BlueprintCallable, Category="Free Gaze")
    bool SubmitSeat(UActorComponent* Provider, FVector SupportUp, float Weight, float EyeDropCm, float Pull);
    // Stabilization controls only induced pitch and roll, never device input.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float HorizonStabilization = 1.f;
    // Optional Core handoff. Call each local tick instead of writing the
    // boom, follower and RMB component. A missing handoff uses stock intent.
    void SubmitBase(ACharacter* Pawn, bool bFirst, float FollowCm, FVector Socket,
                    float NormalFov, float TargetFov);
#if WITH_EDITOR
    FGazeToken ProbeToken;
    FGazeView ProbePreview;
    double ProbeStrideBalance() const { return EyeMotion.Balance; }
    bool bProbeFixedShoulder = false;
    bool bProbeDryStep = false;
#endif
    // Game thread only. Unshaken, world-space look during voluntary free look.
    // For the fitted owner's local pose only. The character retains all
    // gesture, joint-limit and networking decisions. Never drives locomotion.
    bool ReadHeldObservation(const ACharacter& OwnerPawn, FRotator& WorldAim) const;
    bool ReadIntent(FGazeIntent& Out, struct FSceneViewProjectionData& Projection) const;
    // Optional O11 handoff for standard mono views. Query after camera cache update.
    // Matrices map absolute world metres to clip space. Keep stock coverage on false.
    bool ReadFrusta(FGazeIntent& Out, FreeGaze::FViewPair& Views) const;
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
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="80"))
    float RecenterRate = 14.f;

    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float SwitchSeconds = .4f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="4"))
    float SprintDegrees = 0.f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="60"))
    float LookAheadCm = 0.f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float HeadMotion = .75f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float Breathing = .5f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float Landing = .75f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float RunMotion = .75f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float LateralSway = .75f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float AccelerationMotion = .75f;
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="1"))
    float PitchMotion = 1.f;
    // Zero inherits Wayfinder. Explicit values use 65 to 110 degrees.
    UPROPERTY(EditAnywhere, Category="Free Gaze", meta=(ClampMin="0",ClampMax="110"))
    float EyeFov = 0.f;

private:
    TWeakObjectPtr<AWayfinderHUD> OverlayHUD;
    TWeakObjectPtr<APlayerController> OverlayController;
    TWeakObjectPtr<UWorld> OverlayWorld;
    uint64 OverlayGeneration = 0, OverlayEndFrame = MAX_uint64;
    bool SameOverlayOwner(const APlayerController* PC) const;
    bool CanOverlay(const AWayfinderHUD* HUD) const;
    bool OverlayBlocksLook();
    bool OverlayActive();
    void RevokeOverlay();
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<USpringArmComponent> Arm;
    TWeakObjectPtr<class UExplorerGear> Outfit;
    TWeakObjectPtr<class UExplorerExpression> Expression;
    TWeakObjectPtr<ACharacter> BasePawn;
    uint64 BaseFrame = MAX_uint64;
    uint64 SettingsRevision = MAX_uint64;
    bool bBaseFirst = false;
    float BaseDistance = 325.f, BaseFov = 90.f, InspectGoal = 90.f;
    double Inspect = 90.;
    FVector BaseSocket = FVector::ZeroVector;
    TWeakObjectPtr<UActorComponent> Instrument;
    TWeakObjectPtr<UActorComponent> SeatProvider;
    uint64 SeatFrame=MAX_uint64;
    FreeGaze::FSeatSample SeatInput;
    FreeGaze::FSeatMotion Ride;
    bool bRiding = false;
    uint64 Generation = 0;
    FGazeRequest Optics;
    FGazeView Last;
    FGazeIntent Intent;
    FreeGaze::FBlend Blend, Raise;
    FVector ThirdSocket = FVector::ZeroVector;
    FVector Ahead = FVector::ZeroVector;
    FreeGaze::FFollowAxis TravelX, TravelY, ShoulderFollow, DistanceFollow;
    FreeGaze::FEyeMotion EyeMotion;
    FreeGaze::FShoulderMotion ShoulderMotion;
    FRotator PreviousAim = FRotator::ZeroRotator;
    double PairWeight = 0.;
    FVector PairCentre = FVector::ZeroVector;
    double ArmCm = 325., Sprint = 0., NearBlend = 0., LeanRoom = 0.;
    FGazeLensSample RenderedOptics, PriorLens;
    FreeGaze::FBlend Exchange;
    bool bNearBody = false;
    bool bReady = false;
    bool bProjectionDirty = true;
    FVector Previous = FVector::ZeroVector, Offset = FVector::ZeroVector;
    FRotator Orbit = FRotator::ZeroRotator;
    double Distance = 0., FramedShoulder = 22.;
    bool bHeld = false;
    bool bHasObservation = false;
    FRotator Observation = FRotator::ZeroRotator;
    bool bReset = true;
    bool bRelocated = false, bHorizontalFace = false;
    FreeGaze::FClearance Clearance;
    friend class UFreeGazeLocal;
    TWeakObjectPtr<UFreeGazeLocal> SightOwner;
    void ClearSightline();
    bool Owns(UActorComponent* Owner, FGazeToken Token) const;
    bool Matches(UActorComponent* Owner, FGazeToken Token) const;
    ACharacter* ActiveWalker(bool AllowMenu=false) const;
    void Cancel();
    void Present(bool bNear);
    bool bPresentation = false;
};
