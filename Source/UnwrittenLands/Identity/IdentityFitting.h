#pragma once
#include "ExplorerIdentity.h"
#include "GuestFit.h"
#include "Subsystems/WorldSubsystem.h"
#include "Camera/CameraModifier.h"
#include "IdentityFitting.generated.h"
namespace Identity { class FCreatorFitting; struct FCreatorClaim; }
class AHorizonController;
class ACharacter;

// Isolated installation seam. Core can call Install after creating Attire instead.
UCLASS()
class UIdentityWorld : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Initialize(FSubsystemCollectionBase& Collection) override;
    void Deinitialize() override;
private:
    FDelegateHandle Started;
    void Observe(APawn* Walker);
#if WITH_EDITOR
    void StartIdentityReview();
    bool Review(float Delta);
    double Deadline=0.;
    int FrameIndex=0;
    int Phase=0;
    int Film=0;
    FVector Start=FVector::ZeroVector;
    FGuid First;
#endif
};

UCLASS(ClassGroup=(Identity))
class UIdentityFitting : public UActorComponent
{
    GENERATED_BODY()
public:
    UIdentityFitting();
    static void Install(APawn* Walker);
    static UIdentityFitting* ForMenu(AHorizonController* PC);
    void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    bool Preview(const Identity::FLook& Look,const Identity::FCreatorClaim* Claim=nullptr);
    bool HasPortraitForms() const;
    bool HasPackChoice() const { return bPackReady; }
#if WITH_EDITOR
    TWeakPtr<struct FIdentityInspection> ReviewView;
#endif
    void Revert(const Identity::FCreatorClaim* Claim=nullptr);
    bool Commit(Identity::FProfile Next,const Identity::FCreatorClaim* Claim=nullptr);
    const Identity::FProfile& Profile() const { return Local; }
    bool Writable() const { return bReadable; }
    Identity::FGuestFit::EState FitStatus();
    bool Ready() const;

    UPROPERTY(EditAnywhere,Category="Identity",meta=(ClampMin="800",ClampMax="4900",Units="cm"))
    float HatCullDistance=3800.f;
private:
    UFUNCTION()
    void ControllerChanged(APawn* Walker, AController* Before, AController* After);
    void Prepare();
    void SubmitLook(const FGuid& WorldId);
    Identity::FGuestFit Guest;
    void Detail(const Identity::FLook& Look);
    bool FitPack(const Identity::FLook& Look);
    void Millinery(uint8 Style);
    void DampFelt();
    UFUNCTION(Server,Reliable)
    void ServerDress(FGuid WorldId,uint32 Code);
    UFUNCTION(Client,Reliable)
    void ClientDeclined(uint32 Code);
    bool Accept(const FGuid& WorldId,uint32 Code);
#if WITH_EDITOR
    friend class UIdentityWorld;
#endif
    uint32 LastAccepted=0;
    double LastChange=-1.;
    UFUNCTION()
    void OnRep_Detail();

    // Attire owns face pigments and layer coverage. Only additional fit and dye choices travel here.
    UPROPERTY(ReplicatedUsing=OnRep_Detail)
    uint16 Trim=Identity::V1::Unselected;
    UPROPERTY(Transient)
    TObjectPtr<class UProceduralMeshComponent> Headwear;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Felt;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Wool;
    TWeakObjectPtr<UExplorerWardrobe> Dress;
    TWeakObjectPtr<UExplorerAttire> Attire;
    TWeakObjectPtr<AHorizonController> LocalOwner;
    FTimerHandle Retry;
    FVector BaseScale=FVector::OneVector;
    FLinearColor BootDye, Buff, CapeDye, Lining;
    float BrowWidth=.305f, BrowDensity=.94f;
    FExplorerAppearance BaseLook;
    Identity::FProfile Local;
    FString Path,Original;
    uint8 HatStyle=0;
    int LastWet=-1;
    bool bReadable=false;
    void ReleaseIdlePortraits();
    void FinishPortraitForms();
    uint32 PendingPortrait=0;
    FGuid PendingCoast;
    TWeakObjectPtr<AHorizonController> PendingOwner;
    bool bPortraitRequest=false;
    bool bPortraitFinished=false;
    void StreamPortraitForms();
    TSharedPtr<struct FStreamableHandle> PortraitLoad;
    UPROPERTY(Transient)
    TArray<TObjectPtr<UStaticMesh>> PortraitForms;
    bool bAuthoredPack=false;
    bool bPackReady=false;
    bool bPrepared=false;
    bool bEditing=false;
    friend class Identity::FCreatorFitting;
    // A non-owning identity only. Never dereferenced by the component.
    const Identity::FCreatorClaim* ActiveCreator=nullptr;
};

struct FIdentityInspection
{
    // Only the live creator opts in. Other inspections retain their
    // authored keyboard framing, exposure and lighting.
    void SetPresentation(bool bReducedMotion,bool bNeutralFill=true);
    void AdjustInspection(double DeltaDegrees,double DeltaZoomStops);
    void ResetInspection();
    void ReleaseInspection();
    TSharedPtr<struct FExplorerInspectionRig> Presentation;
    bool Inspect(ACharacter* Walker,FMinimalViewInfo& View);
    TFunction<void(bool)> OnObstructed;
    bool FrameBrim=false;
    bool Blocked=false;
    bool Evaluated=false;
#if WITH_EDITOR
    uint64 LastFrame=0;
    int SeenFrame=-1, SeenBearing=-1;
    float SunWeight=0.f, BiasOffset=0.f, Highlights=0.f, Shadows=0.f;
#endif
    TWeakObjectPtr<APawn> Subject;
    TWeakObjectPtr<class AIsland> Coast;
    int Bearing=0;
    int Frame=0;
};
