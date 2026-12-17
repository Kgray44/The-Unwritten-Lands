#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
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
    UExplorerExpression* Action(ACharacter* Companion, FGuid Ticket, bool bAccept) const;

    UFUNCTION(Server, Reliable)
    void ServerOfferHand(ACharacter* Companion);

    UFUNCTION(Server, Reliable)
    void ServerAgreeHand(ACharacter* Companion, FGuid Ticket);

    UFUNCTION(Server, Reliable)
    void ServerEndHand(FGuid Ticket);

#if WITH_EDITORONLY_DATA
    // Authority-only receipts for the two-world fixture. Never replicated.
    UPROPERTY(VisibleInstanceOnly, Transient, Category="Expression|Test")
    int32 StaleReplies = 0;

    UPROPERTY(VisibleInstanceOnly, Transient, Category="Expression|Test")
    int32 RejectedOffers = 0;
#endif

    UFUNCTION(Server, Reliable)
    void ServerSit();

    UFUNCTION(Server, Reliable)
    void ServerStand(FGuid Ticket);

    FGuid SentAgreement;
    FGuid SentEnd;
    double NextLocalOffer = -1.;
    double NextServerOffer = -1.;
};
