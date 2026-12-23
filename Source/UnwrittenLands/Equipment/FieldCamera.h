#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Camera/CameraModifier.h"
#include "Animation/AnimInstance.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "FieldMechanism.h"
#include "FieldFormat.h"
#include "FieldMeter.h"
#include "FieldSubject.h"
#include "FieldHistogram.h"
#include "FieldSighting.h"
#include "../Camera/GazeProjection.h"
#include "Hash/Blake3.h"
#include <atomic>
#include "FieldCamera.generated.h"

class AHorizonController;
class ACharacter;
class UFieldCamera;
class UStaticMeshComponent;
class USoundWave;

enum class EFieldReadiness : uint8 { Unknown, Preparing, Ready };

// Owned by the local player. Wayfinder may consume a completed record without
// opening another store or changing the world save. No seed, path or peer RPC.
struct FFieldPrint
{
    static constexpr uint32 Version=1;
    static constexpr uint32 ManualVersion=2;
    static constexpr uint32 FormatVersion=3;
    FieldKit::PrintShape Shape=FieldKit::PrintShape::Full;
    FIntPoint SourcePixels=FIntPoint::ZeroValue;
    FGuid PhotoId;
    TOptional<FFieldSighting> Sighting;
    bool SameIndividual(const FFieldPrint& Other) const;
    EFieldReadiness DetailAtShutter=EFieldReadiness::Unknown;
    FString Filename;
    FBlake3Hash ImageHash{};
    FieldKit::PrintHistogram Histogram;
    static FString LightLabel(const FieldKit::ExposureDials& Dials,double Bias=0.);
    static FString DistanceLabel(const FieldKit::Optics& LensSetting,double Cm);
    FString JournalCaption(const FString& Selected,const FBlake3Hash& SelectedHash) const;
    TArray<uint8> PackDetails() const;
    // Worker only. Strip ancillary chunks and return a verified PNG to Wayfinder.
    TArray64<uint8> ImageOnlyCopy(const FString& Album) const;
    static TOptional<FFieldPrint> ReadDetails(const FString& Selected,const FBlake3Hash& SelectedHash,
                                              const TArray<uint8>& Bytes);
    FDateTime Utc;
    FGuid World;
    TOptional<double> ServerSeconds;
    TOptional<float> Rain;
    TOptional<FVector2D> Wind;
    FVector Position=FVector::ZeroVector;
    FRotator Rotation=FRotator::ZeroRotator;
    FieldKit::Optics Lens;
    TOptional<FieldKit::ExposureDials> ManualLight;
    // Nonzero only for time-weighted SDR integrations, never a simulated ISO.
    double IntegratedSeconds=0.;
    int32 IntegratedSamples=0;
    float HorizontalFov=0.f;
    FIntPoint Pixels=FIntPoint::ZeroValue;
};

struct FFieldViewIntent
{
    uint32 Generation=0;
    bool Raising=false, Capturing=false, Released=false;
    float DesiredHorizontal=0.f, CurrentHorizontal=0.f;
    FIntPoint Output=FIntPoint::ZeroValue;
    FVector Position=FVector::ZeroVector;
    FRotator Rotation=FRotator::ZeroRotator;
    // Requested central image scale in pixels per metre at 1 m. Use
    // actual frusta for coverage, including indirect contributors.
    double CentreScale=0.;
    TOptional<FreeGaze::FViewPair> Views;
    double ExpiresAt=0.;
};

// The provider only looks up an existing readiness result for this view.
// Never wait, allocate residency or trigger another render in this callback.
DECLARE_DELEGATE_RetVal_OneParam(EFieldReadiness,FReadFieldReadiness,const FFieldViewIntent&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnFieldPrint,const FFieldPrint&);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnFieldViewIntent,const FFieldViewIntent&);

UCLASS(BlueprintType)
class UHandheldDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Equipment") FName TypeId = TEXT("FieldCamera");
    UPROPERTY(EditAnywhere, Category="Equipment") TSoftObjectPtr<UStaticMesh> Instrument =
        TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Game/UnwrittenLands/Equipment/SM_ObservationCamera.SM_ObservationCamera")));
    UPROPERTY(EditAnywhere, Category="Equipment") TObjectPtr<UMaterialInterface> Finish;
    UPROPERTY(EditAnywhere, Category="Feedback") TSoftObjectPtr<USoundWave> ShutterClick;
    UPROPERTY(EditAnywhere, Category="Feedback", meta=(ClampMin="0",ClampMax="1")) float ShutterGain = .55f;
    UPROPERTY(EditAnywhere, Category="Controls") FKey ReviewLast = EKeys::PageUp;
    UPROPERTY(EditAnywhere, Category="Controls") FKey LastHistogram = EKeys::I;
    UPROPERTY(EditAnywhere, Category="Controls") FKey ToggleSound = EKeys::M;
    UPROPERTY(EditAnywhere, Category="Grip") FName CarrySocket = TEXT("hand_r");
    UPROPERTY(EditAnywhere, Category="Grip") FVector HeldCm = FVector(35,3,32);
    UPROPERTY(EditAnywhere, Category="Grip") FVector RaisedCm = FVector(22,1,64);
    UPROPERTY(EditAnywhere, Category="Grip") FVector RightGrip = FVector(-4.5,11.7,-.85);
    UPROPERTY(EditAnywhere, Category="Grip") bool bFitShutter = true;
    UPROPERTY(EditAnywhere, Category="Grip", meta=(EditCondition="bFitShutter")) FVector ShutterCm = FVector(2.31,5.67,4.05);
    UPROPERTY(EditAnywhere, Category="Grip") FVector LeftGrip = FVector(-.25,-10.5,-8.2);
    UPROPERTY(EditAnywhere, Category="Controls") FKey Equip = EKeys::B;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Focus = EKeys::F;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Nearer = EKeys::Z;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Farther = EKeys::X;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Display = EKeys::Tab;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Reset = EKeys::Home;
    UPROPERTY(EditAnywhere, Category="Controls") FKey WhiteBalance = EKeys::End;
    UPROPERTY(EditAnywhere, Category="Controls") FKey Shutter = EKeys::LeftMouseButton;
    UPROPERTY(EditAnywhere, Category="Controls") bool bAllowAirborne = true;
    UPROPERTY(EditAnywhere, Category="Controls") bool bAllowAutofocus = true;
    UPROPERTY(EditAnywhere, Category="Controls") bool bFocusPortraitEyes = true;
    // Advance shallow wildlife focus by at most one frame of consistent visible motion.
    UPROPERTY(EditAnywhere, Category="Controls", meta=(EditCondition="bAllowAutofocus"))
    bool bFollowSubjectMotion = true;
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
    // Allows Wayfinder to describe the held focus control on compatible builds.
    static constexpr bool SupportsFocusLock = true;
    FOnFieldPrint OnFieldPrint;
    // Supply only the bytes already decoded for the selected Wayfinder preview.
    FString CaptionForPreview(const FString& Selected,TConstArrayView<uint8> Png) const;
    TOptional<FFieldPrint> MatchPrint(const FString& Selected,const FBlake3Hash& Hash) const;
    FOnFieldViewIntent OnFieldViewIntent;
    FReadFieldReadiness ReadFieldReadiness;
    UPROPERTY(EditDefaultsOnly, Category="Equipment") TObjectPtr<UHandheldDefinition> Definition;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Equipment") TObjectPtr<UStaticMeshComponent> Prop;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Equipment") bool bSilentShutter = false;
    UPROPERTY(Transient, BlueprintReadOnly, Category="Equipment") int32 VerifiedPrints = 0;
    UFUNCTION(BlueprintPure, Category="Equipment") bool HasFieldPreview() const { return ReviewWanted && ReviewTexture!=nullptr; }
    UFUNCTION(BlueprintPure, Category="Equipment") double FieldFocusDistanceCm() const { return Lens.FocusCm; }
    bool OwnsOptics() const
    {
        return Looking() || ReviewWanted ||
            (Action.State>=FieldKit::Phase::Raising && Action.State<=FieldKit::Phase::Lowering);
    }
    UFUNCTION(BlueprintPure, Category="Equipment") int32 CameraPhase() const { return int32(Action.State); }
    UFUNCTION(BlueprintCallable, Category="Equipment") void Interrupt();
    // The controller must keep routing both input edges, gating only stock zoom.
    bool ConsumesInspect() const
    {
        return WindowGate.AwaitNeutral || Action.Goal!=FieldKit::Intent::Stowed || Latched.Contains(EKeys::RightMouseButton);
    }
    // Opt in only after registering logical Equip (C) and Shutter (LMB).
    void UseCoreBindings(bool Active) { CoreBindings=Active; }
#if WITH_EDITOR
    void TestReviewCancellation();
    void TracePortraitEye(AHorizonController& PC) const;
    void SimulateFullDisk(bool Full) { SimulatedFullDisk=Full; }
    void SimulateBackground(bool Lost) { TestBackground=Lost; }
#endif
    UFUNCTION(BlueprintPure, Category="Equipment") bool GripTargets(FVector& Left, FVector& Right, float& Weight) const;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

private:
    friend struct FFieldAccess;
    friend class UFieldOpticalTrial;
    friend class UFieldGripTrial;
    uint64 PlacedFrame=MAX_uint64;
    void PlaceInstrument(const FVector* CarryWrist=nullptr);
    FieldKit::Mechanism Action;
    FieldKit::Optics Lens;
    FieldKit::ExposureDials LightDials;
    bool ManualExposure=false;
    bool HasLightDials() const;
    bool LightMatches(const FPostProcessSettings& Settings) const;
    UPROPERTY(ReplicatedUsing=OnIntent) uint8 SharedIntent = 0;
    UFUNCTION() void OnIntent();
    UFUNCTION(Server,Reliable) void ServerFirstView(bool First);
    void FaceView(bool Enable);
    bool FirstView=false, Facing=false, SavedOrient=false, SavedDesired=false;
    UFUNCTION(Server,Reliable) void ServerIntent(uint8 Next,uint32 Sequence);
    UFUNCTION(Client,Reliable) void Reconcile(uint8 Accepted,uint32 Sequence);
    UFUNCTION() void DriverChanged(APawn* Pawn,AController* Before,AController* After);
    TWeakObjectPtr<AHorizonController> Driver;
    TWeakObjectPtr<UFieldOpticalTrial> Trial;
    TWeakObjectPtr<UFieldGripTrial> Hands;
    FDelegateHandle DrawHandle, RenderHandle, BeforeHUD, AfterHUD;
    TWeakObjectPtr<class UGameViewportClient> CanvasOwner;
    TWeakObjectPtr<class AWaymarkHUD> Suppressed;
    TWeakObjectPtr<AHorizonController> MaskOwner;
    TWeakObjectPtr<AActor> MaskedBody;
    uint64 FinderFrame=0;
    void BeginFinderFrame();
    void EndFinderFrame();
    UPROPERTY(Transient) TObjectPtr<USoundWave> Click;
    TSet<FKey> Latched;
#if WITH_EDITOR
    friend class FFieldLightProbe;
    uint64 ConfirmedLightFrame=MAX_uint64;
    TSharedPtr<class FFieldLightProbe,ESPMode::ThreadSafe> LightProbe;
    void StartLightProbe();
    void StopLightProbe();
    bool TestBackground=false;
    bool SimulatedFullDisk=false;
#endif
    FieldKit::ForegroundGate WindowGate;
    bool HasFieldWindow() const;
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
    uint64 OpticalFrame=0;
    bool FrameReady(AHorizonController& PC);
    // A brief look at the last verified print without changing the local lens.
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> ReviewTexture;
    // A small, unfiltered crop from the same verified decode as the preview.
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> ReviewCentre;
    bool InspectCentre=false;
    // Same verified snapshot while Page Up remains open. Upload the
    // derived preview only on first use, and release it on close.
    TArray64<uint8> ReviewAid;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> ReviewEdges;
    void OpenReview();
    void ToggleReviewMarks();
    bool ReviewMarked=false;
    void CloseReview();
    TSharedPtr<std::atomic<bool>,ESPMode::ThreadSafe> ReviewCancel;
    bool ReviewLoading=false, ReviewWanted=false;
    double ReviewDeadline=0.;
    uint32 ReviewGeneration=0;
    bool ShowHistogram=false;
    bool CoreBindings = false;
    bool Reduced = false;
    int Display = 0;
    double CarryView=0.;
    bool Grid = false;
    FieldKit::PrintShape PrintFormat=FieldKit::PrintShape::Full;
    uint32 ViewGeneration=0;
    double NextHint=0.;
    FFieldPrint Draft;
    EFieldReadiness Detail=EFieldReadiness::Unknown;
    TOptional<FFieldPrint> LatestPrint;
    // Local, transient review only. No wildlife identity in the receipt.
    TOptional<FVector2D> DraftBracket, LatestBracket;
    TArray<FFieldPrint> RecentPrints;
    void RefreshIntent(bool Closing);
    void RecordView(AHorizonController& PC);
    double LastChange = -1.;
    double LastRequest = -1.;
    double MessageUntil = 0.;
    bool MessageIsError=false;
    FString Message;
    FIntPoint OutputSize = FIntPoint::ZeroValue;
    FString PendingPath;
    double Started = 0.;
    double RequestedAt=0.,ProcessedAt=0.;
    FDelegateHandle ProcessedHandle, PixelHandle;
    void CapturePixels(int32 Width,int32 Height,const TArray<FColor>& Colors);
    void ClearCaptureProbe();
    void CaptureProcessed();
    uint32 PendingId = 0;
    bool Verifying = false;
    void Notice(const FString& Text,bool IsError=false);
    bool HandsOccupied() const;
    void UpdateInput(AHorizonController& PC);
    void Present();
    bool PrepareProp();
    void Select(FieldKit::Intent Next);
    bool Acquire(AHorizonController& PC);
    void Release();
    bool ManualFocus=false, DistantFocus=false, PadHints=false;
    int32 EyeChoice=INDEX_NONE;
    double NextFocus=0., FirstHintUntil=0.;
    FGuid TrackedWorld;
    FName TrackedSpecies;
    void RecordSighting();
    uint32 TrackedId=0;
    FieldKit::SubjectWindow TrackWindow;
    FieldKit::FocusMotion SubjectMotion;
    FieldKit::RingMeter AssistMeter;
    double AssistCm=0.;
    FVector AssistOrigin=FVector::ZeroVector,AssistDirection=FVector::ZeroVector;
    double CentreSurface(AHorizonController& PC,double* FlowerCm=nullptr,int32* SelectedEye=nullptr) const;
    FieldKit::Optics::Correction RingAssist(AHorizonController& PC,double Now);
    double PortraitDepth(AHorizonController& PC,const FVector& Direction,double Limit,int32* SelectedEye=nullptr) const;
    bool ClearSubject(AHorizonController& PC,const FVector& Centre) const;
    TOptional<FVector2D> PresentedMark(AHorizonController& PC,int32 W,int32 H) const;
    FKey FocusHold, RingKey;
    double RingStart=0., RingSample=0.;
    int RingDirection=0;
    bool ShownEquip=false;
    double PortraitEye(AHorizonController& PC,ACharacter& Person,const FVector& Origin,
        const FVector& Direction,double Limit,int32& SelectedEye) const;
    void Focus(AHorizonController& PC,bool Explicit);
    void Shutter(AHorizonController& PC);
    void CheckPrint();
    void VerifyPrint(TArray<FColor>&& Integrated,bool FromViewport=false);
#if WITH_EDITOR
    TSharedPtr<struct FFieldStudy> Study;
    TWeakPtr<struct FFieldReadback,ESPMode::ThreadSafe> PreviousTransfer;
    bool CheckedReadback=false;
    bool FinishingStudy=false;
    TSharedPtr<std::atomic<bool>,ESPMode::ThreadSafe> StudyCancel;
    TUniqueFunction<bool(TArray<FColor>&,const std::atomic<bool>&)> DevelopStudy;
    void StopStudy();
    void SampleStudy(FViewport* Viewport);
    bool StartStudy(AHorizonController& PC);
#endif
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
