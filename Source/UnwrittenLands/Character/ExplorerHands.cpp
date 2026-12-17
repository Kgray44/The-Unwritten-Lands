#include "ExplorerHands.h"

#include "../Horizon.h"
#include "ExplorerExpression.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"

namespace ExplorerHands
{
static AHorizonController* Driver(const ACharacter* Walker)
{
    if (!IsValid(Walker) || Walker->IsActorBeingDestroyed()) return nullptr;
    auto* PC=Cast<AHorizonController>(Walker->GetController());
    return IsValid(PC) && PC->GetPawn()==Walker ? PC : nullptr;
}

static bool Admitted(const ACharacter* Walker)
{
    const auto* PC=Driver(Walker);
    return PC && Walker->HasAuthority() && (PC->IsLocalController() || PC->ClientReady);
}

static bool Current(const UExplorerExpression* State, ACharacter* Companion, FGuid Ticket)
{
    return State && Ticket.IsValid() && State->Expression.Ticket==Ticket &&
        State->Expression.Invitation==EExplorerInvitation::Handshake &&
        State->Expression.Partner==Companion && State->Expression.Gesture==EExplorerGesture::Invited;
}

static bool CanStand(const UExplorerExpression* State,FGuid Ticket)
{
    return State && Ticket.IsValid() && Ticket==State->Expression.Ticket &&
        State->Expression.Gesture==EExplorerGesture::Sit &&
        State->Expression.Invitation==EExplorerInvitation::None && !State->Expression.Partner;
}

static bool CanEnd(const UExplorerExpression* State, FGuid Ticket)
{
    return State && Ticket.IsValid() && State->Expression.Ticket==Ticket &&
        State->Expression.Invitation==EExplorerInvitation::Handshake;
}
}

UExplorerHands::UExplorerHands()
{
    PrimaryComponentTick.bCanEverTick=false;
    SetIsReplicatedByDefault(true);
}

AHorizonController* UExplorerHands::LocalWalker(bool bEnding) const
{
    auto* PC=ExplorerHands::Driver(Cast<ACharacter>(GetOwner()));
    if (!PC || !PC->IsLocalController()) return nullptr;
    if (bEnding) return PC;
    const auto State=PC->LocalWalkState();
    return State.bReady && !State.bShowcase ? PC : nullptr;
}

bool UExplorerHands::RequestSit()
{
    if (!LocalWalker()) return false;
    auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    const double Now=GetWorld()->GetTimeSeconds();
    if (!State || !State->CanExpress() || Now<NextLocalOffer) return false;
    NextLocalOffer=Now+.75;
    ServerSit();
    return true;
}

bool UExplorerHands::RequestStand(FGuid Ticket)
{
    if (!LocalWalker(true) || SentEnd==Ticket ||
        !ExplorerHands::CanStand(GetOwner()->FindComponentByClass<UExplorerExpression>(),Ticket)) return false;
    SentEnd=Ticket;
    ServerStand(Ticket);
    return true;
}

void UExplorerHands::ServerSit_Implementation()
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextServerOffer) return;
    NextServerOffer=Now+.75;
    auto* Walker=Cast<ACharacter>(GetOwner());
    if (!ExplorerHands::Admitted(Walker)) return;
    if (auto* State=Walker->FindComponentByClass<UExplorerExpression>())
        State->PerformGesture(ExplorerHands::Driver(Walker),EExplorerGesture::Sit);
}

void UExplorerHands::ServerStand_Implementation(FGuid Ticket)
{
    auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (ExplorerHands::CanStand(State,Ticket))
        State->CancelExpression(ExplorerHands::Driver(Cast<ACharacter>(GetOwner())),Ticket);
}

bool UExplorerHands::RequestHandshake(ACharacter* Companion)
{
    if (!LocalWalker() || !IsValid(Companion) || Companion==GetOwner() ||
        Companion->GetWorld()!=GetWorld() || !Companion->FindComponentByClass<UExplorerHands>()) return false;
    auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (!State || State->Expression.Gesture!=EExplorerGesture::Idle) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextLocalOffer) return false;
    NextLocalOffer=Now+.75;
    ServerOfferHand(Companion);
    return true;
}

bool UExplorerHands::AgreeToHandshake(ACharacter* Companion, FGuid Ticket)
{
    if (!LocalWalker() || !IsValid(Companion) || Companion->GetWorld()!=GetWorld() ||
        !ExplorerHands::Current(GetOwner()->FindComponentByClass<UExplorerExpression>(),Companion,Ticket)) return false;
    if (Ticket==SentAgreement || Ticket==SentEnd) return false;
    SentAgreement=Ticket;
    ServerAgreeHand(Companion,Ticket);
    return true;
}

bool UExplorerHands::EndHandshake(FGuid Ticket)
{
    if (!LocalWalker(true) ||
        !ExplorerHands::CanEnd(GetOwner()->FindComponentByClass<UExplorerExpression>(),Ticket)) return false;
    if (Ticket==SentEnd) return false;
    SentEnd=Ticket;
    ServerEndHand(Ticket);
    return true;
}

// Derive both controllers from possession and require the same Core world
// and admission as normal play. Never accept a caller-supplied requester,
// client-selected meeting point, clock, transform or animation state.
UExplorerExpression* UExplorerHands::Action(ACharacter* Companion, FGuid Ticket, bool bAccept) const
{
    auto* Walker=Cast<ACharacter>(GetOwner());
    if (!ExplorerHands::Admitted(Walker) || !IsValid(Companion) || Walker==Companion ||
        Companion->GetWorld()!=GetWorld() || !ExplorerHands::Admitted(Companion) ||
        !Companion->FindComponentByClass<UExplorerHands>()) return nullptr;
    auto* State=Walker->FindComponentByClass<UExplorerExpression>();
    if (!State || (bAccept && !ExplorerHands::Current(State,Companion,Ticket))) return nullptr;
    TActorIterator<AIsland> Island(GetWorld());
    if (!Island || !Island->Ready || !Island->WorldId.IsValid() || Island->IsShowcase()) return nullptr;
    return State;
}

void UExplorerHands::ServerOfferHand_Implementation(ACharacter* Companion)
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextServerOffer) return;
    NextServerOffer=Now+.75;
    if (auto* State=Action(Companion,FGuid(),false))
    {
        if (State->OfferHandshake(ExplorerHands::Driver(Cast<ACharacter>(GetOwner())),Companion)) return;
#if WITH_EDITORONLY_DATA
        ++RejectedOffers;
#endif
    }
}

void UExplorerHands::ServerAgreeHand_Implementation(ACharacter* Companion, FGuid Ticket)
{
#if WITH_EDITORONLY_DATA
    const auto* Current=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (Current && Current->Expression.Ticket!=Ticket) ++StaleReplies;
#endif
    if (auto* State=Action(Companion,Ticket,true))
        State->AcceptHandshake(ExplorerHands::Driver(Cast<ACharacter>(GetOwner())),Ticket);
}

void UExplorerHands::ServerEndHand_Implementation(FGuid Ticket)
{
    auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (ExplorerHands::CanEnd(State,Ticket))
        State->CancelExpression(ExplorerHands::Driver(Cast<ACharacter>(GetOwner())),Ticket);
}
