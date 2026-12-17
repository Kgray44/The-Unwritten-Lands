#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Camera/CameraModifier.h"
#include "Animation/AnimInstance.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "FieldMechanism.h"
#include "FieldCamera.generated.h"

class AHorizonController;
class UFieldCamera;
class UStaticMeshComponent;

UCLASS(BlueprintType)
class UHandheldDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Equipment") FName TypeId = TEXT("FieldCamera");
    UPROPERTY(EditAnywhere, Category="Equipment") TSoftObjectPtr<UStaticMesh> Instrument =
        TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/UnwrittenLands/Equipment/SM_FieldCamera.SM_FieldCamera")));
    UPROPERTY(EditAnywhere, Category="Equipment") TObjectPtr<UMaterialInterface> Finish;
    UPROPERTY(EditAnywhere, Category="Grip") FName CarrySocket = TEXT("hand_r");
    UPROPERTY(EditAnywhere, Category="Grip") FVector HeldCm = FVector(35,3,32);
    UPROPERTY(EditAnywhere, Category="Grip") FVector RaisedCm = FVector(22,1,64);
    UPROPERTY(EditAnywhere, Category="Grip") FVector RightGrip = FVector(-4,9,-2);
    UPROPERTY(EditAnywhere, Category="Grip") FVector LeftGrip = FVector(2,-8,-5);
    UPROPERTY(EditAnywhere, Category="Controls") FKey Equip = EKeys::C;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Focus = EKeys::F;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Nearer = EKeys::Z;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Farther = EKeys::X;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Display = EKeys::Tab;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Reset = EKeys::Home;
    UPROPERTY(EditAnywhere, Category="Controls") FKey WhiteBalance = EKeys::End;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Shutter = EKeys::LeftMouseButton;
    UPROPERTY(EditAnywhere, Category="Controls") bool bAllowAirborne = true;
    UPROPERTY(EditAnywhere, Category="Controls") bool bAllowAutofocus = true;
    UPROPERTY(EditAnywhere, Category="Controls") bool bToggleRaise = true;
};

// Stock-only shim for 8212cf4. No persistent edits to the camera, arm or profile.
UCLASS(Transient)
class UFieldOpticalTrial : public UCameraModifier
{
    GENERATED_BODY()
public:
    UFieldOpticalTrial();
    TWeakObjectPtr<UFieldCamera> Owner;
    virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& View) override;
};

UCLASS(Transient)
class UFieldGripTrial : public UAnimInstance
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<UFieldCamera> Equipment;
    virtual void NativePostEvaluateAnimation() override;
};

UCLASS(ClassGroup=(Equipment), meta=(BlueprintSpawnableComponent))
class UFieldCamera : public UActorComponent
{
    GENERATED_BODY()
public:
    UFieldCamera();
    UPROPERTY(EditDefaultsOnly, Category="Equipment") TObjectPtr<UHandheldDefinition> Definition;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Equipment") TObjectPtr<UStaticMeshComponent> Prop;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Equipment") int32 VerifiedPrints = 0;
    UFUNCTION(BlueprintPure, Category="Equipment") int32 CameraPhase() const { return int32(Action.State); }
    UFUNCTION(BlueprintCallable, Category="Equipment") void Interrupt();
    UFUNCTION(BlueprintPure, Category="Equipment") bool GripTargets(FVector& Left, FVector& Right, float& Weight) const;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

private:
    friend class UFieldOpticalTrial;
    FieldKit::Mechanism Action;
    FieldKit::Optics Lens;
    UPROPERTY(ReplicatedUsing=OnIntent) uint8 SharedIntent = 0;
    UFUNCTION() void OnIntent();
    UFUNCTION(Server,Reliable) void ServerIntent(uint8 Next,uint32 Sequence);
    UFUNCTION(Client,Reliable) void Reconcile(uint8 Accepted,uint32 Sequence);
    UFUNCTION() void DriverChanged(APawn* Pawn,AController* Before,AController* After);
    TWeakObjectPtr<AHorizonController> Driver;
    TWeakObjectPtr<UFieldOpticalTrial> Trial;
    TWeakObjectPtr<UFieldGripTrial> Hands;
    FDelegateHandle DrawHandle, RenderHandle;
    uint32 Prediction = 0;
    uint64 ShutterFrame = 0;
    void Rendered(class FViewport* Viewport);
    bool Looking() const { return Trial.IsValid() || GazeId!=0; }
    TWeakObjectPtr<UCameraModifier> Coordinator;
    uint64 GazeId = 0;
    double AwaitSince = 0.;
    bool Gaze(AHorizonController& PC,bool Initial);
    void EndGaze();
    FVector LastPosition = FVector::ZeroVector;
    bool RestoreThird = false;
    bool Applied = false;
    bool Reduced = false;
    int Display = 0;
    bool Grid = false;
    double LastChange = -1.;
    double LastRequest = -1.;
    double MessageUntil = 0.;
    FString Message;
    FIntPoint OutputSize = FIntPoint::ZeroValue;
    FString PendingPath;
    double Started = 0.;
    uint32 PendingId = 0;
    bool Verifying = false;
    void Notice(const FString& Text);
    void UpdateInput(AHorizonController& PC);
    void Present();
    bool PrepareProp();
    void Select(FieldKit::Intent Next);
    bool Acquire(AHorizonController& PC);
    void Release();
    void Focus(AHorizonController& PC);
    void Shutter(AHorizonController& PC);
    void CheckPrint();
    void Draw(class AHUD* HUD,class UCanvas* Canvas);
};

UCLASS()
class UFieldCameraTrial : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
private:
    void Observe(APawn* Pawn);
    FDelegateHandle Listener;
};
