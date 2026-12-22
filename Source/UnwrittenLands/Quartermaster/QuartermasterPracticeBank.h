#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "QuartermasterBankPresentation.h"
#include "QuartermasterDeliveryComponent.h"
#include "QuartermasterPracticeBank.generated.h"
class ACharacter;
class AIsland;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UBoxComponent;
// Disposable solo fixture. Nothing is granted to the world inventory or saved.
UCLASS()
class AQuartermasterPracticeBank : public AActor
{
    GENERATED_BODY()
public:
    AQuartermasterPracticeBank();
    static AQuartermasterPracticeBank* Find(ACharacter& Player);
    static AQuartermasterPracticeBank* Create(ACharacter& Player,AIsland& Island);
    bool Interact(ACharacter& Player);
#if UE_BUILD_DEVELOPMENT
    FVector ProbePoint(Quartermaster::DeliveryTarget Target) const;
    Quartermaster::DeliveryTarget ProbeFocus() const {return Focus().Target;}
    uint64 ProbeRevision() const {return Delivery->Snapshot().Revision;}
    bool ProbeComplete() const {using Quartermaster::Support;const auto S=Delivery->Visual();return S.RailInstalled&&S.Crate==Support::Bench&&S.Spare==Support::Drawer&&S.Line==Support::Rail;}
#endif
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    bool Initialize(ACharacter& Player);
    bool Ready() const;
    Quartermaster::DeliveryFocus Focus() const;
    bool ClearTarget(Quartermaster::DeliveryTarget Target) const;
    void Refresh();
    USceneComponent* Anchor(USceneComponent* Parent,FVector Location);
    UStaticMeshComponent* Piece(USceneComponent* Parent,FVector Location,FVector Size,FColor Color,bool Hit=true,bool Round=false);
    UPROPERTY() TObjectPtr<UQuartermasterDeliveryComponent> Delivery;
    UPROPERTY() TObjectPtr<UQuartermasterBankPresentation> Presentation;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UMaterialInterface> Finish;
    UPROPERTY() TObjectPtr<UMaterialInterface> Canvas;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Hands;
    UPROPERTY(Transient) TObjectPtr<USceneComponent> Belt;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> CrateMesh;
    UPROPERTY(Transient) TObjectPtr<UBoxComponent> LineMesh;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> RailMesh;
    FQuartermasterBankBindings Bindings{};
    TWeakObjectPtr<ACharacter> Walker;
    uint64 Frame=0,Command=0;
    bool bOffer=false;
};
