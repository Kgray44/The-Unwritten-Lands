#pragma once

#include "../Horizon.h"
#include "WayfinderII/CablePointer.h"
#include "WayfinderHUD.generated.h"

class SWayfinderMenu;
namespace WayfinderII { struct FSubmittedGesture; class SWheel; class SWorkshop; class FOverlayAccess; class FPlacement; class FDevicePrompt; enum class EDeviceInput : uint8; }
enum class EExplorerGesture : uint8;
class FWayfinderSession;
namespace WildwoodStudio::ForestArt { struct FStudioVisualReadiness; }

// Selected explicitly by the test URL. Windward's normal mode remains Core's.
UCLASS()
class AWayfinderMode : public AHorizonMode
{
    GENERATED_BODY()
public:
    AWayfinderMode();
};

UCLASS(Blueprintable)
class AWayfinderHUD : public AWaymarkHUD
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Wayfinder|Ink")
    FLinearColor SlateSea = FLinearColor::FromSRGBColor(FColor(13,32,40));
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Wayfinder|Ink")
    FLinearColor Paper = FLinearColor::FromSRGBColor(FColor(251,244,224));
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Wayfinder|Ink")
    FLinearColor Brass = FLinearColor::FromSRGBColor(FColor(234,199,138));
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Wayfinder|Motion", meta=(ClampMin="0",ClampMax="0.4"))
    float RevealSeconds = .18f;

    UFUNCTION(BlueprintCallable, Category="Wayfinder")
    void OpenFieldMenu();
    void OpenFieldActions();
    bool StudioEntryBlocked() const{return StudioCurtainActive&&!IsFieldMenuOpen();}
    bool WorkshopOffer(FString& Hint) const;
    void EnterWorkshop();
    bool IsGestureWheelOpen() const { return Wheel.IsValid(); }
    void OpenGestureWheel(FKey Key,bool Toggle);
    void CloseGestureWheel(bool Book=false,bool Restore=true);
    void TrackGesture(ACharacter* Walker,const WayfinderII::FSubmittedGesture& Request);
    bool LegacyActions() const;
    // Only an accepted cable adjustment may follow a Use press.
    void ConfigureDevices(const TArray<FKey>& Logical);
    bool DeviceInput(WayfinderII::EDeviceInput Action);
    bool DeviceActive() const;
    void CancelDevice();
    bool CaptureCableClick(EInputEvent Event);
    bool CaptureConductorKey(FKey Key,EInputEvent Event);
    void DispatchDevices();
    void ConfigureConstruction(FKey Use,const TArray<FKey>& Commands);
    void OpenConstruction();
    void EnterConstruction();
    void UseFieldTarget();
    void ConstructionInput(int32 Command);
    bool ConstructionActive() const;
    void CancelConstruction();
    void SetActionBook(bool Active);
    UFUNCTION(BlueprintCallable, Category="Wayfinder")
    void CloseFieldMenu();
    UFUNCTION(BlueprintPure, Category="Wayfinder")
    bool IsFieldMenuOpen() const { return Menu.IsValid(); }
    void Viewfinder(bool Active);
    bool OpenFieldCrafting();
#if UE_BUILD_DEVELOPMENT
    bool ProbeRadianceCommand(const FString& Command);
    bool ProbeLanternCommand(const FString& Command);
    TOptional<FVector2D> LanternProbePreviousWind;
    TOptional<FVector> LanternWindSpeciesRoot;
    // Private native witness state, not a gameplay bookmark.
    TOptional<FVector> LanternCoverageGroundAnchor;
    TWeakObjectPtr<class AIsland> LanternCoverageGroundIsland;
    TOptional<FTransform> LanternWindSourcePose;
    TWeakObjectPtr<UPrimitiveComponent> LanternWindSourceGroup;
    int32 LanternWindSourceIndex=INDEX_NONE;
    TOptional<bool> LanternWindPreviousDynamicShadows;
    FBox LanternWindSourceBounds{ForceInit};
    FVector LanternWindSourceRootLocal=FVector::ZeroVector;
    TArray<FVector> LanternWindContactWorld;
    double LanternWindSpeciesHeight=0.,LanternWindSpeciesRadius=0.;
    FString LanternWindSpeciesAsset;
    TWeakObjectPtr<class ACameraActor> LanternWindSpeciesCamera;
    TArray<TWeakObjectPtr<AActor>> LanternWindCameraHiddenActors;
    bool ProbeGliderSettings();
    bool ProbeLivingAirWildwood();
    bool ProbeLivingAirWildwoodReturn();
    bool ProbeResumeDeliveryReceipt(bool Oldest);
    bool ProbeOpenMaterialBrowser();
    bool ProbeGameplayInventory();
    bool ProbeOpenGameplayCraftingPage();
    bool ProbePlaceGameplayStation();
    bool ProbeCraftGameplayStation();
    bool ProbeResetGameplayStation();
    bool ProbeSelectAndCraftMaterial();
    bool ProbeResumeMaterialHistory();
    bool ProbeFollowMaterialHistory();
    bool ProbeDisplayMaterialBasket();
    bool ProbeVerifyMaterialBasket() const;
#endif
#if WITH_EDITOR
    UFUNCTION(BlueprintCallable, Category="Wayfinder|Review")
    bool ReviewFieldChoice(const FString& Label);
    bool ReviewWorkshop(const FString& Command);
#endif

    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
#if UE_BUILD_DEVELOPMENT
    bool ProbeAltitude(double& Metres) const
    {
        Metres=LastAltitudeM;
        return LastAltitudeFrame!=MAX_uint64&&GFrameCounter-LastAltitudeFrame<=3;
    }
#endif
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    TSharedPtr<FWayfinderSession> Session;
private:
    TSharedPtr<SWayfinderMenu> Menu;
    friend class WayfinderII::SWheel;
    TSharedPtr<WayfinderII::FOverlayAccess> GestureAccess;
    TSharedPtr<WayfinderII::SWheel> Wheel;
    TSharedPtr<WayfinderII::SWorkshop> Workshop;
    void DrawWorkshop();
    // One explicit Workshop release can request a preview after the walk camera returns.
    struct FGroundEntry
    {
        TWeakObjectPtr<APlayerController> Player;
        TWeakObjectPtr<APawn> Body;
        FGuid WorldId;
        uint64 Frame=0;
        double Deadline=0.;
    };
    TOptional<FGroundEntry> GroundEntry;
    void LeaveWorkshop(bool Restore=true);
    TSharedPtr<WayfinderII::FPlacement> Construction;
    void DrawConstruction();
    TSharedPtr<WayfinderII::FDevicePrompt> DevicePrompt;
    WayfinderII::CablePointer CableMouse;
    uint8 ConductorHeld=0, ConductorPressed=0;
    TOptional<uint64> LastDeviceUse;
    bool DragByMouse=false;
    bool DeviceAdjusting() const;
    bool CutterInput(WayfinderII::EDeviceInput Action);
    bool CutterActive() const;
    bool InspectingCable() const;
    TWeakObjectPtr<APlayerController> CutterOwner;
    void PutAwayCutter();
    void AdjustDevice(bool Released);
    bool DeviceReady() const;
    bool DrawDevice();
    FTimerHandle GestureTimer;
    FTimerHandle ConstructionTimer;
    EMouseCaptureMode PriorCapture=EMouseCaptureMode::CapturePermanently;
    EMouseLockMode PriorLock=EMouseLockMode::LockOnCapture;
#if WITH_EDITOR
    void StartWheelReview();
#endif
    void PadActions();
    TWeakObjectPtr<UGameViewportClient> Viewport;
    TWeakObjectPtr<ULocalPlayer> Player;
    bool HadCursor = false;
    bool OwnPause = false;
    bool ResumePause = false;
    void TryFrontDoor();
    void OpenBook(bool Direct);
    void PossessionChanged(APawn*);
    void ReleaseMenu(bool RestoreFocus);
    FTimerHandle ArrivalTimer;
    void StartStudioArrivalCurtain();
    void ReleaseStudioArrivalCurtain();
    bool DrawStudioArrivalCurtain();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    double HanamiAttendedControlAt=0.;
    bool HanamiAttendedControlEligible=false;
    bool HanamiAttendedControlMoving=false;
    bool HanamiAttendedControlSeen=false;
#endif
    bool StudioCurtainActive=false,StudioCurtainOwnInput=false;
    double StudioCurtainStarted=0.,StudioCurtainLastProbe=0.,StudioCurtainReveal=0.;
    uint64 StudioCurtainResidentFrame=0;
    int32 StudioCurtainCompleted=0,StudioCurtainReadyStreak=0;
    bool StudioCurtainTexturesReady=false;
    TSharedPtr<WildwoodStudio::ForestArt::FStudioVisualReadiness,ESPMode::ThreadSafe> StudioCurtainWitness;
    void DrawInstruments();
    void DrawAltitude(const AIsland& Land);
#if UE_BUILD_DEVELOPMENT
    uint64 LastAltitudeFrame=MAX_uint64;
    double LastAltitudeM=0.;
#endif
    void CheckInvitation();
    TWeakObjectPtr<class UFieldCamera> WatchedCamera;
    void WatchPrints();
    void RememberPrint(const struct FFieldPrint& Print);
    FGuid LastInvitation;
    FString InvitationNotice;
    double NextInvitation = 0.;
    void DrawPerformance();
    double RateStart = 0.;
    uint64 RateFrame = 0;
    FString RateLabel;
    uint64 LastMarkedPhoto = MAX_uint64;
    void SampleField();
    double NextSample = 0.;
    TArray<FString> Readings;
    FVector GustLevels = FVector::ZeroVector;
    float WindAngle = 0.f;
    bool HasWind = false;
#if UE_BUILD_DEVELOPMENT
    void StartStudioReview();
    bool StudioReviewStep(float Dt);
    int32 StudioReviewIndex=0;
    double StudioReviewAt=0.;
    uint64 StudioColdFrame=0,StudioResidentFrame=0;
    FVector StudioWalkStart=FVector::ZeroVector;
#endif
#if WITH_EDITOR
    void StartReview();
    bool ReviewStep(float Dt);
    bool StudioCoverageStep(float Dt);
    bool StudioLightTransportStep(float Dt);
    bool CompassReviewStep(float Dt);
    int32 ReviewCompassBloomBaseline=INDEX_NONE;
    int32 ReviewIndex = 0;
    int32 FileWaits = 0;
    FVector WalkStart = FVector::ZeroVector;
    double WalkDistance = 0.;
    int32 ReelFrame = 0;
    bool ReviewSecondRoute = false;
    int32 ReviewPropertyPage = 3;
    double ReviewAt = 0.;
    FGuid FirstWorld;
    TArray<double> ReviewTimes;
    bool ProfileStep(float Dt);
#endif
};
