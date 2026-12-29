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
// Separate solo fixture. Only explicit practice receipts persist; no world inventory grant or save.
UCLASS()
class AQuartermasterPracticeBank : public AActor
{
    GENERATED_BODY()
public:
    AQuartermasterPracticeBank();
    static AQuartermasterPracticeBank* Find(ACharacter& Player);
    static AQuartermasterPracticeBank* Create(ACharacter& Player,AIsland& Island,bool Resume=false,const FString& ReceiptName=FString());
#if !UE_BUILD_SHIPPING
    static AQuartermasterPracticeBank* CreateLight(ACharacter& Player,AIsland& Island,bool Resume);
    bool StartLight(const AIsland& Land,bool Resume);
    bool SaveLight() const;
    bool CanPackLight() const;
    FString LightPage() const;
    FString EditLight(int32 Field,int32 Delta);
    FString LightSetting(int32 Field) const;
    bool PracticeAir(const FVector& At,const FVector2D& Wind,double Exposure,FVector& Out) const;
    bool HasLight() const {return TrialLight.IsValid();}
private:
    TSharedPtr<struct FBankLight> TrialLight;
    void TickLight();
public:
#endif
    bool SavePractice() const;
    static bool HasPracticeReceipt();
    static TArray<FString> PracticeReceiptNames();
    static bool PreviewPracticeReceipt(const FString& ReceiptName,uint64& Revision,Quartermaster::State* Snapshot=nullptr);
    bool Interact(ACharacter& Player);
    bool CanUseCrafting(const ACharacter& Player) const;
    FVector CraftingOutputLocation() const;
    Quartermaster::DeliveryVisual InventoryCustody() const {return Delivery->Visual();}
#if UE_BUILD_DEVELOPMENT
    FVector ProbePoint(Quartermaster::DeliveryTarget Target) const;
    FVector ProbeCraftingPoint() const {return CraftingOutputLocation()+GetActorForwardVector()*-28.+FVector(0,0,-4.);}
    bool ProbeSavePracticeAt(int64 RequestedTick) const;
    bool ProbeReceiptOrder(int64 FirstTick,const TArray<uint64>& Revisions) const;
    Quartermaster::DeliveryTarget ProbeFocus() const {return Focus().Target;}
    uint64 ProbeRevision() const {return Delivery->Snapshot().Revision;}
    bool ProbeGuideVisible() const {return bOffer&&!ActivePrompt.IsEmpty();}
    bool ProbeResumedCoil() const {using Quartermaster::Support;const auto S=Delivery->Visual();return S.RailInstalled&&S.Crate==Support::Bench&&S.Spare==Support::Drawer&&S.Line==Support::Belt;}
    bool ProbeComplete() const {using Quartermaster::Support;const auto S=Delivery->Visual();return S.RailInstalled&&S.Crate==Support::Bench&&S.Spare==Support::Drawer&&S.Line==Support::Rail;}
#endif
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    static AQuartermasterPracticeBank* Place(ACharacter& Player,AIsland& Island,bool Resume,const FString& ReceiptName,const FTransform* Saved);
    bool Initialize(ACharacter& Player);
    bool RestorePractice(const FString& ReceiptName);
    bool SavePracticeAt(int64 RequestedTick) const;
    bool Ready() const;
    bool CraftingFocused() const;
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
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> CraftingTray;
    UPROPERTY(Transient) TObjectPtr<UBoxComponent> LineMesh;
    UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> RailMesh;
    FQuartermasterBankBindings Bindings{};
    TWeakObjectPtr<ACharacter> Walker;
    uint64 Frame=0,Command=0;
    bool bOffer=false;
    FString ActivePrompt;
    double PromptRefreshAt=0.;
    Quartermaster::DeliveryOffer LastPromptOffer{};
    bool LastPromptBlocked=false;
};
