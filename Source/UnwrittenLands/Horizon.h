#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Horizon.generated.h"

class UProceduralMeshComponent;
class UInputMappingContext;
class UCameraComponent;
class UMaterialInterface;

USTRUCT(BlueprintType)
struct FIslandRecipe
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="World")
    int32 Seed = 31;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="World", meta=(ClampMin="256",ClampMax="1024",Units="m"))
    float Radius = 512;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="World", meta=(ClampMin="10",ClampMax="150",Units="m"))
    float Relief = 84;

    UPROPERTY(BlueprintReadOnly, Category="World")
    int32 Version = 1;
};

UCLASS()
class AIsland : public AActor
{
    GENERATED_BODY()
public:
    AIsland();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing=OnRep_Recipe, Category="Island")
    FIslandRecipe Recipe;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island")
    TObjectPtr<UMaterialInterface> TerrainMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Island")
    TObjectPtr<UMaterialInterface> OceanMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weather", meta=(Units="m/s"))
    FVector2D WindVelocity = FVector2D(6.,2.);

    UFUNCTION(CallInEditor, Category="Island")
    void Preview();

    UFUNCTION(CallInEditor, Category="Island")
    void ClearPreview();

    UFUNCTION(BlueprintPure, Category="Island")
    float ElevationMetres(FVector2D Metres) const;

    bool Ready = false;
    uint32 Digest = 0;
    bool Landing(FVector& Location, int32 Offset = 0) const;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Island")
    TObjectPtr<UProceduralMeshComponent> Land;

    UPROPERTY(VisibleAnywhere, Category="Island")
    TObjectPtr<UProceduralMeshComponent> Sea;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> Water;

    UFUNCTION()
    void OnRep_Recipe();
    void Build();
};

UCLASS()
class AHorizonController : public APlayerController
{
    GENERATED_BODY()
public:
    AHorizonController();
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Delta) override;
    UPROPERTY(EditDefaultsOnly, Category="Movement", meta=(ClampMin="100", ClampMax="900"))
    float WalkSpeed = 430;
    UPROPERTY(EditDefaultsOnly, Category="Movement", meta=(ClampMin="100", ClampMax="1200"))
    float SprintSpeed = 760;
    UPROPERTY(EditDefaultsOnly, Category="Camera", meta=(ClampMin="150", ClampMax="600"))
    float FollowDistance = 325;
    UPROPERTY(EditDefaultsOnly, Category="Controls")
    TArray<TObjectPtr<UInputMappingContext>> Mappings;
    UFUNCTION(Server,Reliable)
    void ServerReady(uint32 RecipeDigest);
    UFUNCTION(Server,Reliable)
    void ServerSprint(bool bSprint);
    UFUNCTION(BlueprintCallable, Category="Camera")
    void ToggleView();
    bool ClientReady = false;
private:
    bool SentReady = false;
    bool FirstPerson = false;
    bool Sprinting = false;
    void StartSprint();
    void StopSprint();
    void ApplySpeed(bool bSprint);
    TWeakObjectPtr<ACharacter> Current;
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<class USpringArmComponent> Boom;
    FVector CameraOffset = FVector::ZeroVector;
};

UCLASS()
class AHorizonMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHorizonMode();
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* Player) override;
    virtual void StartPlay() override;
    void Admit(AHorizonController* Player);
};
