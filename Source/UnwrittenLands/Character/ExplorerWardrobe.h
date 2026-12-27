#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ExplorerDynamics.h"
#include "ExplorerWardrobe.generated.h"

class AIsland;
class UExplorerGear;
class UExplorerExpression;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTexture2D;
namespace ExplorerDrape { struct Frame; }
struct FExplorerMantle;
struct FExplorerHair;
struct FIslandSample;

// An editable look. Colours are linear reflectance at the midtone.
// The iris tint never affects the sclera, pupil or eyelids.
USTRUCT(BlueprintType)
struct FExplorerAppearance
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(HideAlphaChannel))
    FLinearColor SkinTone = FLinearColor(.424f,.246f,.151f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(HideAlphaChannel))
    FLinearColor IrisColor = FLinearColor(.062f,.048f,.023f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(HideAlphaChannel))
    FLinearColor HairColor = FLinearColor(.033f,.016f,.009f);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="-1",ClampMax="2"))
    float TipLengthCm = .45f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0",ClampMax="2"))
    float HairResponse = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0",ClampMax="1"))
    float RainClumping = .76f;
};

// Only a deliberate fitting crosses the network. Do not duplicate the
// local rain, blink, gaze or spring histories. A missing override keeps each
// designer's wardrobe defaults, including on a late-created visual follower.
USTRUCT()
struct FExplorerFitting
{
    GENERATED_BODY()

    UPROPERTY()
    FExplorerAppearance Look;
    UPROPERTY()
    bool bCustom = false;
};
UCLASS(ClassGroup=(Character))
class UExplorerAttire : public UActorComponent
{
    GENERATED_BODY()

public:
    UExplorerAttire();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Fitting")
    bool Wear(APlayerController* Requester, bool bTunic, bool bBoots, bool bCloak);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Fitting")
    bool ChooseAppearance(APlayerController* Requester, const FExplorerAppearance& Look);

    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Fitting")
    bool RestoreAppearance(APlayerController* Requester);

    const FExplorerFitting& Fitting() const { return Selection; }

    UPROPERTY(ReplicatedUsing=Refresh, BlueprintReadOnly, Category="Fitting")
    uint8 Worn = 7;

    UFUNCTION()
    void Refresh();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(ReplicatedUsing=OnRep_Fitting)
    FExplorerFitting Selection;

    UFUNCTION()
    void OnRep_Fitting();

    bool CanFit(const APlayerController* Requester) const;
    void PublishFitting();
};

// An optional visual follower of the existing character. All assets are
// regular editor references. Empty slots leave the base layer in place.
UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerWardrobe : public UActorComponent
{
    GENERATED_BODY()
public:
    UExplorerWardrobe();

    UPROPERTY(EditDefaultsOnly, Category="Fitting")
    TObjectPtr<USkeletalMesh> TunicAsset;
    UPROPERTY(EditDefaultsOnly, Category="Fitting")
    TObjectPtr<USkeletalMesh> BootsAsset;
    // Optional single-slot leather with per-side wetness in the reference pose.
    UPROPERTY(EditDefaultsOnly, Category="Fitting")
    TObjectPtr<UMaterialInterface> BootFinish;
    UPROPERTY(EditDefaultsOnly, Category="Fitting")
    bool bUseBootWaterline = false;
    UPROPERTY(EditDefaultsOnly, Category="Fitting")
    TObjectPtr<UStaticMesh> PortraitAsset;
    // Optional compatible face material. Leave empty to use the fitted mesh's own finish.
    UPROPERTY(EditDefaultsOnly, Category="Portrait")
    TObjectPtr<UMaterialInterface> PortraitFinish;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Portrait")
    FExplorerAppearance Appearance;

    // Optional material channels. One is pupil radius offset, the other
    // counter-rotates the eyes about their own pivots for close targets.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Portrait")
    bool bAdaptiveEyes = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0", ClampMax="1"))
    float LightResponse = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0", ClampMax="1"))
    float NearFocus = 1.f;
    // Local presentation only, following a mutually accepted handshake.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0", ClampMax="1"))
    float GripGlance = 1.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Portrait")
    float PupilRadius = .3175f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Portrait")
    float ConvergenceDegrees = 0.f;

    UFUNCTION(BlueprintCallable, Category="Portrait")
    void SetAppearance(const FExplorerAppearance& NewLook);

    UPROPERTY(BlueprintReadOnly, Category="Portrait")
    float HairWetness = 0.f;

    // Fraction of angular velocity retained at a turn. Independent of wind.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0", ClampMax="1"))
    float TurnResponse = 0.f;

    // Keep some of the weight of the cut in world space during head tilts.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait", meta=(ClampMin="0", ClampMax="1"))
    float HairGravity = 0.f;

    // The Wren underlayer and the matching JawContact material control.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Portrait")
    bool bFitHairAtJaw = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Portrait")
    bool bSimulateHairVolume = false;

    // Hair guide positions in head space for fitting and diagnostics.
    UFUNCTION(BlueprintPure, Category="Portrait")
    FVector GetHairGuideOffset(int32 Index) const;

    // Successful solves and texture submissions since the latest exposure reset.
    UFUNCTION(BlueprintPure, Category="Portrait")
    int64 GetHairStepCount() const;
    UFUNCTION(BlueprintPure, Category="Portrait")
    int64 GetHairUploadCount() const;

    UPROPERTY(BlueprintReadOnly, Category="Portrait")
    float LidTension = 0.f;
    UPROPERTY(BlueprintReadOnly, Category="Portrait")
    float GreetingSmile = 0.f;

    UPROPERTY(EditDefaultsOnly, Category="Fitting")
    FVector HeadOffset = FVector(0.,0.,-1.);
    UPROPERTY(EditDefaultsOnly, Category="Cloak")
    TObjectPtr<UMaterialInterface> Wool;
    UPROPERTY(EditDefaultsOnly, Category="Cloak", meta=(ClampMin="70", ClampMax="135"))
    float DropCm = 112.f;
    UPROPERTY(EditDefaultsOnly, Category="Cloak", meta=(ClampMin="52", ClampMax="110"))
    float HemWidthCm = 83.f;
    UPROPERTY(EditDefaultsOnly, Category="Cloak", meta=(ClampMin="0", ClampMax="2"))
    float WindResponse = 1.f;

    UPROPERTY(EditDefaultsOnly, Category="Cloak", meta=(ClampMin="0", ClampMax="1.5"))
    float FlutterResponse = 1.f;

    // Fitted at creation. Zero keeps the original sleeve curve.
    UPROPERTY(EditDefaultsOnly, Category="Cloak", meta=(ClampMin="0", ClampMax="1"))
    float RearShoulderEase = 0.f;

    // Keep the cloak outside the posed tunic. The wearer still owns
    // movement and collision. This only acts on the outer garment.
    UPROPERTY(EditDefaultsOnly, Category="Cloak")
    bool bTunicContact = true;
    UPROPERTY(EditDefaultsOnly, Category="Cloak", meta=(ClampMin="0.25", ClampMax="2.5", Units="cm"))
    float TunicSeparationCm = 1.f;

    UPROPERTY(BlueprintReadOnly, Transient, Category="Fitting")
    TObjectPtr<USkeletalMeshComponent> Tunic;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Fitting")
    TObjectPtr<USkeletalMeshComponent> Boots;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Fitting")
    TObjectPtr<UStaticMeshComponent> Portrait;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Cloak")
    TObjectPtr<UProceduralMeshComponent> Cloak;
    UPROPERTY(BlueprintReadOnly, Category="Cloak")
    FVector Hem = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Cloak")
    float HemWetness = 0;
    UPROPERTY(BlueprintReadOnly, Category="Cloak")
    float ShoulderWetness = 0;
    UPROPERTY(BlueprintReadOnly, Category="Cloak")
    float SunExposure = 0;
    UPROPERTY(BlueprintReadOnly, Category="Cloak")
    float DryRate = 0;
    UPROPERTY(BlueprintReadOnly, Category="Portrait")
    FVector HairDrift = FVector::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Category="Cloak")
    int32 ClothSteps = 0;
    UPROPERTY(BlueprintReadOnly, Category="Fitting")
    FVector2D GazeDegrees = FVector2D::ZeroVector;
    UPROPERTY(BlueprintReadOnly, Transient, Category="Portrait")
    int64 GazeSubmissions = 0;

    void ApplyFitting(const FExplorerFitting& Fitting);
    void ApplyClothes(uint8 Worn);
    // Sample on the game thread after this wearer's bones finalize.
    // Only the shoulder basis, tilt and four sleeves are fitting inputs.
    // Resample on confirmation. No cape state or ownership is transferred.
    bool ReadFittingPose(const USkeletalMeshComponent& Wearer,FTransform& Shoulder,
                         ExplorerDrape::Frame& Pose) const;
    void RefreshTrailPack();
    UFUNCTION(BlueprintPure, Category="Cloak")
    bool HasPackContact() const;
    void ResetExposure(float InitialWetness);
    float DryingRate(const FIslandSample& Air);
    void Sample(const AIsland& Coast, const FIslandSample& Air, double Seconds);
    void View(bool bFirst, bool bNear);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;

private:
    void SubmitGaze();
    TWeakObjectPtr<UExplorerExpression> IdleSource;
    TOptional<FLinearColor> SubmittedGaze;
    float BlinkPhase = 0.f;
    double GazeElapsed = 0.;
    bool bGazeDue = false;
    ExplorerDynamics::FEyeResponse EyeResponse;
    FExplorerAppearance AuthoredLook;
    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<UExplorerGear> Gear;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Face;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> HairField;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> Garments;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> BootLeather;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> TunicCloth;
    TMap<FName,FLinearColor> DryFabrics;
    TSharedPtr<FExplorerMantle> Mantle;
    TSharedPtr<FExplorerHair> Hair;
    bool bNearView = false;
    bool bShaded = false;
    double LastShadeQuery = -1.;
};
