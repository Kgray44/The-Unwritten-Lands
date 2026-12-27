#include "ExplorerHands.h"
#include "../Traverse/TravellingGesture.h"

#include "../Horizon.h"
#include "ExplorerExpression.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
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

static bool Current(const UExplorerExpression* State, EExplorerInvitation Kind, ACharacter* Companion, FGuid Ticket)
{
    return State && Ticket.IsValid() && State->Expression.Ticket==Ticket &&
        Kind!=EExplorerInvitation::None && State->Expression.Invitation==Kind &&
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
#if UE_BUILD_DEVELOPMENT
    PrimaryComponentTick.bCanEverTick=FParse::Param(FCommandLine::Get(),TEXT("TraverseWindfall"));
    PrimaryComponentTick.TickGroup=TG_PostPhysics;
#else
    PrimaryComponentTick.bCanEverTick=false;
#endif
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

#define LOCTEXT_NAMESPACE "ExplorerHands"

FText UExplorerHands::GestureIssue(EExplorerGesture Gesture) const
{
    const auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (!LocalWalker() || !State)
        return LOCTEXT("NoWalker","Return to your explorer to use gestures.");
    if (State->Expression.Gesture!=EExplorerGesture::Idle)
        return LOCTEXT("Busy","Finish the current gesture or invitation first.");
    if (Gesture==EExplorerGesture::Wave)
    {
        bool Left=false;
        if (!State->CanWave(Left))
            return State->OccupiedHands()>=3 ? LOCTEXT("HandsFull","Free a hand to wave.") :
                LOCTEXT("WaveFooting","Walk or stand on solid ground to wave.");
    }
    else if (!State->CanExpress())
        return LOCTEXT("Still","Stand still on solid ground.");
    if (GetWorld()->GetTimeSeconds()<NextLocalOffer)
        return LOCTEXT("Wait","Wait a moment before trying again.");
    switch (Gesture)
    {
    case EExplorerGesture::Sit:
        if (State->OccupiedHands()) return LOCTEXT("SitHands","Free both hands before sitting down.");
        if (!State->HasSeatSupport())
            return LOCTEXT("Seat","Find dry ground with room for your hips and boots.");
        break;
    case EExplorerGesture::Wave:
    case EExplorerGesture::Point:
    case EExplorerGesture::Look:
    case EExplorerGesture::Rest:
    case EExplorerGesture::Portrait:
        break;
    default:
        return LOCTEXT("Unsupported","This action is unavailable.");
    }
    return FText::GetEmpty();
}

FText UExplorerHands::PairIssue(EExplorerInvitation Kind,ACharacter* Companion,FVector FocusPoint) const
{
    // Paired greetings still require a stationary stance.
    const FText Issue=GestureIssue(EExplorerGesture::Look);
    if (!Issue.IsEmpty()) return Issue;
    if (!IsValid(Companion) || Companion==GetOwner() || Companion->GetWorld()!=GetWorld() ||
        !Companion->FindComponentByClass<UExplorerHands>())
        return LOCTEXT("Pick","Choose another explorer nearby.");
    const auto* Other=Companion->FindComponentByClass<UExplorerExpression>();
    if (!Other || !Other->CanExpress())
        return LOCTEXT("Other","Wait for your companion to stand still and finish their action.");
    const auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    switch (Kind)
    {
    case EExplorerInvitation::HighFive:
    case EExplorerInvitation::Handshake:
        if (!(Kind==EExplorerInvitation::HighFive ? State->CanOfferHighFive(Companion) : State->CanOfferHandshake(Companion)))
            return LOCTEXT("Reach","Face each other a metre apart on level ground with a clear reach.");
        break;
    case EExplorerInvitation::Greeting:
    case EExplorerInvitation::SharedView:
    case EExplorerInvitation::Portrait:
        if (!State->CanOfferGreeting(Companion))
            return LOCTEXT("Near","Stand a few steps apart at a similar height.");
        if (Kind!=EExplorerInvitation::Greeting && !State->HasSharedSightline(Companion,Kind,FocusPoint))
            return Kind==EExplorerInvitation::Portrait ?
                LOCTEXT("Lens","Both face a clear photo point between 1.8 and 18 metres away.") :
                LOCTEXT("Look","Choose a point both can see ahead, 6 to 200 metres away.");
        break;
    default:
        return LOCTEXT("Unsupported","This action is unavailable.");
    }
    return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE

bool UExplorerHands::BeginRequest()
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextLocalOffer || !LocalWalker()) return false;
    NextLocalOffer=Now+.75;
    return true;
}

bool UExplorerHands::RequestGesture(EExplorerGesture Gesture)
{
    if (!GestureIssue(Gesture).IsEmpty() || !BeginRequest()) return false;
    ServerGesture(Gesture);
    return true;
}

bool UExplorerHands::QuickSolo(EExplorerGesture Requested,FGuid Observed)
{
    using SoloAction=Traverse::Action;
    const auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (!State || State->Expression.Invitation!=EExplorerInvitation::None ||
        State->Expression.Partner || State->Expression.Ticket!=Observed) return false;
    const auto Current=State->Expression.Gesture;
    const auto Kind=[](EExplorerGesture Gesture)
    {
        if (Gesture==EExplorerGesture::Wave) return SoloAction::Wave;
        if (Gesture==EExplorerGesture::Sit) return SoloAction::Sit;
        return SoloAction::None;
    };
    if (Current!=EExplorerGesture::Idle && Kind(Current)==SoloAction::None) return false;
    const auto Edge=Requested==EExplorerGesture::Idle ? SoloAction::Cancel : Kind(Requested);
    if (Edge==SoloAction::Sit && Current==EExplorerGesture::Idle && !GestureIssue(Requested).IsEmpty()) return false;
    return Traverse::QuickExpression(*this,Edge,Kind(Current),Observed);
}

bool UExplorerHands::RequestPair(EExplorerInvitation Kind,ACharacter* Companion,FVector FocusPoint)
{
    if (!PairIssue(Kind,Companion,FocusPoint).IsEmpty() || !BeginRequest()) return false;
    const bool Aimed=Kind==EExplorerInvitation::SharedView || Kind==EExplorerInvitation::Portrait;
    ServerOffer(Kind,Companion,Aimed ? FocusPoint : FVector::ZeroVector);
    return true;
}

bool UExplorerHands::AgreePair(EExplorerInvitation Kind,ACharacter* Companion,FGuid Ticket)
{
    if (!LocalWalker() || !IsValid(Companion) || Companion->GetWorld()!=GetWorld() ||
        !ExplorerHands::Current(GetOwner()->FindComponentByClass<UExplorerExpression>(),Kind,Companion,Ticket) ||
        Ticket==SentAgreement || Ticket==SentEnd) return false;
    SentAgreement=Ticket;
    ServerAgree(Kind,Companion,Ticket);
    return true;
}

bool UExplorerHands::EndExpression(FGuid Ticket)
{
    if (!LocalWalker(true) || !Ticket.IsValid() || Ticket==SentEnd) return false;
    const auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (!State || State->Expression.Ticket!=Ticket) return false;
    SentEnd=Ticket;
    ServerEnd(Ticket);
    return true;
}

// Preserve dispatch semantics for the original callers, including the
// obstruction test that deliberately sends a locally plausible request.
bool UExplorerHands::RequestSit()
{
    const auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (!State || !State->CanExpress() || !BeginRequest()) return false;
    ServerGesture(EExplorerGesture::Sit);
    return true;
}

bool UExplorerHands::RequestStand(FGuid Ticket)
{
    return ExplorerHands::CanStand(GetOwner()->FindComponentByClass<UExplorerExpression>(),Ticket) &&
        EndExpression(Ticket);
}

bool UExplorerHands::RequestHandshake(ACharacter* Companion)
{
    const auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>();
    if (!IsValid(Companion) || Companion==GetOwner() || Companion->GetWorld()!=GetWorld() ||
        !Companion->FindComponentByClass<UExplorerHands>() || !State ||
        State->Expression.Gesture!=EExplorerGesture::Idle || !BeginRequest()) return false;
    ServerOffer(EExplorerInvitation::Handshake,Companion,FVector::ZeroVector);
    return true;
}

bool UExplorerHands::AgreeToHandshake(ACharacter* Companion, FGuid Ticket)
{
    return AgreePair(EExplorerInvitation::Handshake,Companion,Ticket);
}

bool UExplorerHands::EndHandshake(FGuid Ticket)
{
    return ExplorerHands::CanEnd(GetOwner()->FindComponentByClass<UExplorerExpression>(),Ticket) &&
        EndExpression(Ticket);
}

bool UExplorerHands::AdmitRequest()
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextServerOffer || !ExplorerHands::Admitted(Cast<ACharacter>(GetOwner()))) return false;
    NextServerOffer=Now+.75;
    TActorIterator<AIsland> Island(GetWorld());
    return Island && Island->Ready && Island->WorldId.IsValid() && !Island->IsShowcase();
}

void UExplorerHands::ServerGesture_Implementation(EExplorerGesture Gesture)
{
    if (!AdmitRequest()) return;
    if (auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>())
        State->PerformGesture(ExplorerHands::Driver(Cast<ACharacter>(GetOwner())),Gesture);
}

// Controllers, clocks and contact targets always come from authority.
// A proposed point of interest has to pass both sightlines again on consent.
UExplorerExpression* UExplorerHands::Action(ACharacter* Companion) const
{
    auto* Walker=Cast<ACharacter>(GetOwner());
    if (!ExplorerHands::Admitted(Walker) || !IsValid(Companion) || Walker==Companion ||
        Companion->GetWorld()!=GetWorld() || !ExplorerHands::Admitted(Companion) ||
        !Companion->FindComponentByClass<UExplorerHands>()) return nullptr;
    TActorIterator<AIsland> Island(GetWorld());
    if (!Island || !Island->Ready || !Island->WorldId.IsValid() || Island->IsShowcase()) return nullptr;
    return Walker->FindComponentByClass<UExplorerExpression>();
}

void UExplorerHands::ServerOffer_Implementation(EExplorerInvitation Kind,ACharacter* Companion,FVector FocusPoint)
{
    if (!AdmitRequest()) return;
    auto* State=Action(Companion);
    if (!State) return;
    auto* PC=ExplorerHands::Driver(Cast<ACharacter>(GetOwner()));
    switch (Kind)
    {
    case EExplorerInvitation::Greeting: State->OfferGreeting(PC,Companion); break;
    case EExplorerInvitation::SharedView: State->OfferView(PC,Companion,FocusPoint); break;
    case EExplorerInvitation::Portrait: State->OfferPortrait(PC,Companion,FocusPoint); break;
    case EExplorerInvitation::HighFive: State->OfferHighFive(PC,Companion); break;
    case EExplorerInvitation::Handshake:
        if (State->OfferHandshake(PC,Companion)) return;
#if WITH_EDITORONLY_DATA
        ++RejectedOffers;
#endif
        break;
    default: break;
    }
}

void UExplorerHands::ServerAgree_Implementation(EExplorerInvitation Kind,ACharacter* Companion,FGuid Ticket)
{
    auto* State=Action(Companion);
    if (!ExplorerHands::Current(State,Kind,Companion,Ticket))
    {
#if WITH_EDITORONLY_DATA
        if (State && State->Expression.Ticket!=Ticket) ++StaleReplies;
#endif
        return;
    }
    auto* PC=ExplorerHands::Driver(Cast<ACharacter>(GetOwner()));
    switch (Kind)
    {
    case EExplorerInvitation::Greeting: State->AcceptGreeting(PC,Ticket); break;
    case EExplorerInvitation::SharedView: State->AcceptView(PC,Ticket); break;
    case EExplorerInvitation::Portrait: State->AcceptPortrait(PC,Ticket); break;
    case EExplorerInvitation::HighFive: State->AcceptHighFive(PC,Ticket); break;
    case EExplorerInvitation::Handshake: State->AcceptHandshake(PC,Ticket); break;
    default: break;
    }
}

void UExplorerHands::ServerEnd_Implementation(FGuid Ticket)
{
    if (auto* State=GetOwner()->FindComponentByClass<UExplorerExpression>())
        State->CancelExpression(ExplorerHands::Driver(Cast<ACharacter>(GetOwner())),Ticket);
}
