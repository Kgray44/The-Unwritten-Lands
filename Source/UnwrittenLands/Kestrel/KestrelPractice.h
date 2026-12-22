#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Assembly.h"
#include "MovementBoundary.h"
#include "KestrelPractice.generated.h"

class AIsland;
class ACharacter;
class UCharacterMovementComponent;
class UProceduralMeshComponent;

// First playable, opt-in, solo flight practice. No item grant, shared save
// or network prediction change. Native movement and collision remain owner.
UCLASS()
class UKestrelPractice : public UActorComponent
{
    GENERATED_BODY()
public:
    UKestrelPractice();
    bool Start(AIsland* Land);
    bool ToggleWing();
    bool Armed() const { return bArmed; }
    void Stop();
    virtual void TickComponent(float Delta,ELevelTick Tick,FActorComponentTickFunction* Function) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    bool Ready() const;
    bool ClearWing() const;
    void Fold();
    void ShowWing();
    TWeakObjectPtr<AIsland> Island;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<UCharacterMovementComponent> Movement;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> WingMesh;
    Kestrel::MovementState State{};
    Kestrel::Rig Rig{};
    bool bArmed=false,bAirOverride=false;
    float PriorAirControl=0.f;
    uint64 Frame=0,Sequence=0;
};
