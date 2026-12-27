#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ExplorerExpression.h"
#include "ExplorerHands.generated.h"

class ACharacter;
class AHorizonController;
class UExplorerExpression;

// Attach only to a possessed Core explorer with a replicated expression
// component. Return values mean submitted, not accepted. Bind presentation
// to the replicated invitation, partner, ticket and gesture.
UCLASS(ClassGroup=(Character), meta=(BlueprintSpawnableComponent))
class UExplorerHands : public UActorComponent
{
    GENERATED_BODY()

public:
    UExplorerHands();
#if UE_BUILD_DEVELOPMENT
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
#endif

    // Local availability for Wayfinder. An empty reason permits a request.
    // Authority checks again at dispatch, consent and throughout the action.
    UFUNCTION(BlueprintPure, Category="Expression")
    FText GestureIssue(EExplorerGesture Gesture) const;

    UFUNCTION(BlueprintPure, Category="Expression")
    FText PairIssue(EExplorerInvitation Kind, ACharacter* Companion, FVector FocusPoint) const;

    UFUNCTION(BlueprintCallable, Category="Expression")
    bool RequestGesture(EExplorerGesture Gesture);

    bool RequestWave() { return RequestGesture(EExplorerGesture::Wave); }

    // Compass can bind these to logical pressed edges without opening a modal.
    // Quote the displayed ticket for a toggle or cancellation. No contextual Use.
    UFUNCTION(BlueprintCallable, Category="Expression")
    bool QuickSolo(EExplorerGesture Requested, FGuid Observed);

    UFUNCTION(BlueprintCallable, Category="Expression")
    bool RequestPair(EExplorerInvitation Kind, ACharacter* Companion, FVector FocusPoint);

    UFUNCTION(BlueprintCallable, Category="Expression")
    bool AgreePair(EExplorerInvitation Kind, ACharacter* Companion, FGuid Ticket);

    UFUNCTION(BlueprintCallable, Category="Expression")
    bool EndExpression(FGuid Ticket);


    UFUNCTION(BlueprintCallable, Category="Expression")
    bool RequestHandshake(ACharacter* Companion);

    UFUNCTION(BlueprintCallable, Category="Expression")
    bool AgreeToHandshake(ACharacter* Companion, FGuid Ticket);

    // Decline, retract or stop. This path stays open during a view change.
    UFUNCTION(BlueprintCallable, Category="Expression")
    bool EndHandshake(FGuid Ticket);

    // Solo requests. End only the current sit, never a companion's invitation.
    UFUNCTION(BlueprintCallable, Category="Expression")
    bool RequestSit();

    UFUNCTION(BlueprintCallable, Category="Expression")
    bool RequestStand(FGuid Ticket);

private:
    AHorizonController* LocalWalker(bool bEnding=false) const;
    UExplorerExpression* Action(ACharacter* Companion) const;
    bool BeginRequest();
    bool AdmitRequest();

    UFUNCTION(Server, Reliable)
    void ServerOffer(EExplorerInvitation Kind, ACharacter* Companion, FVector FocusPoint);

    UFUNCTION(Server, Reliable)
    void ServerAgree(EExplorerInvitation Kind, ACharacter* Companion, FGuid Ticket);

    UFUNCTION(Server, Reliable)
    void ServerEnd(FGuid Ticket);

#if WITH_EDITORONLY_DATA
    // Authority-only receipts for the two-world fixture. Never replicated.
    UPROPERTY(VisibleInstanceOnly, Transient, Category="Expression|Test")
    int32 StaleReplies = 0;

    UPROPERTY(VisibleInstanceOnly, Transient, Category="Expression|Test")
    int32 RejectedOffers = 0;
#endif

    UFUNCTION(Server, Reliable)
    void ServerGesture(EExplorerGesture Gesture);

#if UE_BUILD_DEVELOPMENT
    TSharedPtr<struct FTraverseFieldTrial> TraverseTrial;
#endif
    FGuid SentAgreement;
    FGuid SentEnd;
    double NextLocalOffer = -1.;
    double NextServerOffer = -1.;
};
