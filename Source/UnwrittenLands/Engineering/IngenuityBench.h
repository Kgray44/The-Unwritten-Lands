#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Instrument.h"
#include "IngenuityBench.generated.h"

class AIsland;
class UPointLightComponent;
class UStaticMeshComponent;
namespace Ingenuity { struct FMillSound; struct FMillRigging; }
namespace Ingenuity::Forge { struct FStation; }

// Optional authority-owned apparatus. Only the isolated workshop routes keys.
UCLASS()
class AIngenuityBench : public AActor
{
    GENERATED_BODY()
public:
    AIngenuityBench();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    virtual void SetActorHiddenInGame(bool bNewHidden) override;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Engineering")
    TObjectPtr<AIsland> Site;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Engineering")
    FGuid StructureId;
    UPROPERTY(EditAnywhere, Category="Engineering")
    FLinearColor Timber=FLinearColor(.36f,.13f,.045f);

    // A mount is bound only by the host after Homestead clears support,
    // overlap, ownership, clearance and the approach to the gate.
    bool AttachToSupport(APlayerController* Builder, AIsland* Island, FGuid Left, FGuid Right,
                         TFunction<bool()> SupportsPresent);
    // Hold both bays until host retirement, including while packed.
    bool NeedsSupport(FGuid Entity) const { return Entity.IsValid() && (Support==Entity || FarSupport==Entity); }
    bool InspectFor(APlayerController* PC, Ingenuity::FInspection& Out) const;
    bool Available(APlayerController* PC, const Ingenuity::FInspection& Seen, Ingenuity::Action Op) const;
    bool Request(APlayerController* PC, const Ingenuity::FInspection& Seen, Ingenuity::Action Op);
    const Ingenuity::Machine& Read() const { return Rig; }
    double WindSample() const { return WindMps; }
    bool SavePayload(FGuid World, TArray<uint8>& Out) const;
    bool RestorePayload(FGuid World, const TArray<uint8>& In);
    UFUNCTION(BlueprintPure, Category="Engineering")
    FTransform GateGrip() const;

private:
    friend class AIngenuityPlayer;
    friend class UIngenuityField;
    bool FieldStand=false;
    TSharedPtr<Ingenuity::FMillSound> Sound;
    TSharedPtr<Ingenuity::FMillRigging> Rigging;
    bool Operate(Ingenuity::Action Action);
    Ingenuity::Machine Rig;
    double WindMps=-1.;
    FGuid SampleWorld;
    FGuid Support, FarSupport;
    FGuid Installation;
    uint64 Revision=1;
    uint32 SiteDigest=0;
    TFunction<bool()> ValidateMount;
    bool MountedIn(FGuid World) const;
    bool CanReach(APlayerController* PC) const;
    void MakeParts();
    void Present(double Seconds=0.);
    void UpdateSchedule(double Seconds=0.);
    TArray<TArray<USceneComponent*>> Groups;
    USceneComponent *Wheel=nullptr, *Pinion=nullptr, *Gear=nullptr, *Crate=nullptr, *GateHandle=nullptr;
    UStaticMeshComponent *Upper=nullptr, *Lower=nullptr, *Marker=nullptr;
    TArray<USceneComponent*> Jet;
    USceneComponent *PumpIndicator=nullptr,*Needle=nullptr;
    USceneComponent *RiserA=nullptr, *RiserB=nullptr;
    USceneComponent *MotorPulley=nullptr, *Crank=nullptr, *Linkage=nullptr, *Slider=nullptr;
    bool ShowingSaw=true;
    UPointLightComponent* Lamp=nullptr;
    UPointLightComponent* LampB=nullptr;
    UPointLightComponent* LampC=nullptr;
    double LastWatts[3]={-1.,-1.,-1.};
    class UMaterialInstanceDynamic *GlassA=nullptr, *GlassB=nullptr, *GlassC=nullptr;
    USceneComponent *Selector=nullptr, *Dynamo=nullptr, *Vanes=nullptr, *WindHead=nullptr;
    USceneComponent *FloatArm=nullptr, *Coupler=nullptr, *CellGauge=nullptr;
    TArray<USceneComponent*> Spray;
    double YawIntoWind=0.;
    int Shown=-1;
    bool Preview=false;
};

UCLASS()
class AIngenuityMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AIngenuityMode();
    virtual void StartPlay() override;
};

UCLASS()
class AIngenuityPlayer : public APlayerController
{
    GENERATED_BODY()
public:
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void PlayerTick(float Seconds) override;
    UPROPERTY(Transient)
    TObjectPtr<AIngenuityBench> Bench;
    FString Notice;
    bool Inspect=true;
    bool Previewing() const;
    TOptional<Ingenuity::Switchboard> Draft;
#if WITH_EDITOR
    TSharedPtr<Ingenuity::Forge::FStation> Station;
#endif
private:
    float NoticeLeft=0.f;
    TArray<uint8> Checkpoint;
    TOptional<Ingenuity::Machine> LiveCheckpoint;
    int Pad=0;
    int SavedPad=0;
    int Orientation=0, SavedOrientation=0;
    double Orbit=0.;
    double SavedCircuitJ=0.;
#if WITH_EDITOR
    void Review();
    int Frame=0;
    bool Failed=false;
    double HiddenJ=0.;
    TArray<uint8> UnseenState;
#endif
};

UCLASS()
class AIngenuityPanel : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
