#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Machine.h"
#include "IngenuityBench.generated.h"

class AIsland;
class UPointLightComponent;
class UStaticMeshComponent;

// Optional authority-owned apparatus. Only the isolated workshop routes keys.
UCLASS()
class AIngenuityBench : public AActor
{
    GENERATED_BODY()
public:
    AIngenuityBench();
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;

    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Engineering")
    TObjectPtr<AIsland> Site;
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Engineering")
    FGuid StructureId;
    UPROPERTY(EditAnywhere, Category="Engineering")
    FLinearColor Timber=FLinearColor(.36f,.13f,.045f);

    bool Operate(Ingenuity::Action Action);
    const Ingenuity::Machine& Read() const { return Rig; }
    double WindSample() const { return WindMps; }
    bool SavePayload(FGuid World, TArray<uint8>& Out) const;
    bool RestorePayload(FGuid World, const TArray<uint8>& In);
    UFUNCTION(BlueprintPure, Category="Engineering")
    FTransform GateGrip() const;

private:
    Ingenuity::Machine Rig;
    double WindMps=-1.;
    FGuid SampleWorld;
    void MakeParts();
    void Present();
    void UpdateSchedule();
    TArray<TArray<USceneComponent*>> Groups;
    USceneComponent *Wheel=nullptr, *Pinion=nullptr, *Gear=nullptr, *Crate=nullptr, *GateHandle=nullptr;
    UStaticMeshComponent *Upper=nullptr, *Lower=nullptr, *Line=nullptr, *Stream=nullptr, *Marker=nullptr;
    UPointLightComponent* Lamp=nullptr;
    int Shown=-1;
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
private:
    TArray<uint8> Checkpoint;
    int Pad=0;
#if WITH_EDITOR
    void Review();
    int Frame=0;
    bool Failed=false;
#endif
};

UCLASS()
class AIngenuityPanel : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
