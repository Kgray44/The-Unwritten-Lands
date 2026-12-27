#include "Homestead.h"
#include "HomeFrame.h"
#include "HomePose.h"
#include "HomeRules.h"
#include "HomeRepair.h"
#include "../Horizon.h"
#include "../Character/ExplorerExpression.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

// Local authority only. No input mapping, harness startup, client trust or
// optimistic state. The regular host transaction still decides every change.
namespace HomeIntent
{
inline FHomeReply Deny(EHomeBlock Why)
{
    return {EHomeOutcome::Rejected,Why,{}};
}

inline FHomeReply Accept()
{
    return {EHomeOutcome::Accepted,EHomeBlock::None,{}};
}

// Read-only drawing aid. Use the ledger snapshot and the solved pose, never
// the reusable ghost's original Piece or an unrelated service port.
static TOptional<FVector> SupportPoint(const FHomePreview& P,const FHomeLedger& L,
                                      const AHomeAssembly* Realized,const FVector& Origin)
{
    using K=EHomeKind;
    if (!CanMarkSupport(P)) return {};
    const auto* Base=L.Find(P.Support);
    if (!Base || !IsValid(Realized) || Realized->Piece!=*Base || !HomeRules::Deck(Base->Kind)) return {};
    FHomePiece Fit;
    Fit.Kind=P.Kind;
    Fit.Socket=P.Socket;
    HomeRules::Attach(Fit,*Base);
    if (!P.Transform.GetLocation().Equals(Origin+Fit.At,.01) ||
        !P.Transform.GetRotation().Equals(Fit.Facing().Quaternion(),.0001)) return {};

    if (HomeRules::Extension(P.Kind) || P.Kind==K::Stairs)
    {
        const auto B=HomeRules::Bounds(Base->Kind);
        const auto Edge=BayEdge(P.Socket,B.X,B.Y);
        return Origin+Base->Point(Edge.X,Edge.Y,0.);
    }
    if (P.Kind==K::Beam)
    {
        // The positive-Y end meets the post at this socket. Both ends were
        // checked by Braced when Propose succeeded at this ledger revision.
        return Origin+Fit.Point(0.,HomeRules::Bounds(P.Kind).Y,0.);
    }
    if (P.Kind==K::Roof)
    {
        const FHomePiece* Walls[4]{};
        const FHomePiece* Posts[4]{};
        for (const auto& Part : L.Pieces)
        {
            if (Part.Base!=P.Support || Part.Socket>=4) continue;
            if (HomeRules::Panel(Part.Kind)) Walls[Part.Socket]=&Part;
            if (Part.Kind==K::Column) Posts[Part.Socket]=&Part;
        }
        const auto* Bearing=RoofSupport(P.Socket,Walls,Posts);
        if (!Bearing) return {};
        return Origin+Bearing->Point(0.,0.,HomeRules::Bounds(Bearing->Kind).High);
    }
    return Origin+Fit.At; // panel threshold, rail or column foot
}

static bool ClearSight(const ACharacter& Walker,const AHomeAssembly& Part,const FVector& Point)
{
    // A shoulder camera can see around a wall. Require a second clear line
    // from the pawn to the selected point, even when the camera hit is real.
    const FVector Eye=Walker.GetPawnViewLocation();
    if (Eye.ContainsNaN() || Point.ContainsNaN()) return false;
    FHitResult Hit;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(HomeUseSight),false,&Walker);
    return !Walker.GetWorld()->LineTraceSingleByChannel(Hit,Eye,Point,ECC_Visibility,Params) ||
        Hit.GetActor()==&Part;
}
}

EHomeBlock UHomeBuilder::CatalogAccess() const
{
    return LocalAccess(true);
}

EHomeBlock UHomeBuilder::LocalAccess(bool Browsing) const
{
    if (!IsInGameThread() || !ControlsEnabled() || !GetWorld() || !IsRegistered()) return EHomeBlock::Unavailable;
    const auto* PC=Cast<AHorizonController>(GetOwner());
    if (!PC || !PC->IsLocalController() || !PC->GetCharacter()) return EHomeBlock::Unavailable;
    const auto* H=Homes();
    if (!H || !H->GetOwner() || !H->CollisionReady() || H->GetWorld()!=GetWorld()) return EHomeBlock::Unavailable;
    const auto* Movement=PC->GetCharacter()->GetCharacterMovement();
    if (!Movement || !Movement->IsMovingOnGround()) return EHomeBlock::Busy;
    const auto Access=HomeIntent::Permission(PC->HasAuthority() && H->GetOwner()->HasAuthority(),
        Author==UHomestead::Host(),H->State().Shared);
    if (Access!=EHomeBlock::None) return Access;
    if (!Browsing) return Available() ? EHomeBlock::None : EHomeBlock::Unavailable;
    FString Reason;
    return CanBegin(Reason) ? EHomeBlock::None : EHomeBlock::Unavailable;
}

FHomeTarget UHomeBuilder::Inspect() const
{
    FHomeTarget Out;
    if (Mill) return Out;
    const auto Access=LocalAccess();
    Out.UseBlock=Out.EditBlock=Access;
    if (Access!=EHomeBlock::None) return Out;
    const auto* PC=CastChecked<AHorizonController>(GetOwner());
    auto* Walker=PC->GetCharacter();
    const auto* H=Homes();
    const auto& L=H->State();
    Out.World=L.World;
    Out.Serial=L.Serial;
    Out.Shared=L.Shared;
    Out.Session=Session;
    Out.Walker=Walker;
    const FVector Origin=H->Island().GetActorLocation();
    const FVector Local=Walker->GetActorLocation()-Origin;
    const FVector Forward=Walker->GetActorForwardVector();
    const auto* Layer=Walker->FindComponentByClass<UExplorerExpression>();
    const bool ChairReady=Layer && HomeIntent::ChairProvider<UExplorerExpression>;
    auto* Player=Walker->GetPlayerState();
    const FHomePiece* Piece=nullptr;
    bool Seated=false,Nearby=false;
    FHomePose Pose;
    // Leaving your own seat must never require turning toward it. The
    // replicated use and start time distinguish two sits on the same chair.
    if (ChairReady && Player && ReadHomePose(*Walker,Pose) && Pose.Action==1)
    {
        for (const auto& Use : H->Uses)
        {
            if (Use.Player!=Player || Use.Action!=1 || Use.Start!=Pose.StartSeconds) continue;
            Piece=L.Find(Use.Id);
            if (!Piece || Piece->Kind!=EHomeKind::Chair)
            {
                Out.UseBlock=Out.EditBlock=EHomeBlock::Stale;
                return Out;
            }
            Seated=true;
            Out.SeatStart=Use.Start;
            Out.Anchor=Use.Anchor.GetLocation();
            break;
        }
    }
    const auto* Hit=Seated ? nullptr : HomeFrame::Trace(*PC,Out.Anchor);
    if (!Seated && ChairReady && !Open && (!Hit || HomeRules::Deck(Hit->Piece.Kind)))
    {
        const auto* Rest=HomeRules::NearbyRest(L,Local,Forward);
        if (Rest && Rest->Kind==EHomeKind::Chair)
        {
            Nearby=true;
            Piece=Rest;
            Out.Anchor=Origin+Rest->Point(0,0,46);
        }
    }
    if (!Piece && IsValid(Hit)) Piece=L.Find(Hit->Piece.Id);
    if (!Piece || !Offers(Piece->Kind) || HomeRules::Packed(*Piece))
    {
        Out.UseBlock=Out.EditBlock=EHomeBlock::NoTarget;
        return Out;
    }
    const auto* Part=H->Parts.FindRef(Piece->Id).Get();
    if (!IsValid(Part) || !Piece->Builder.IsValid() || Part->Piece!=*Piece || (!Seated && !Nearby && Part!=Hit))
    {
        Out.UseBlock=Out.EditBlock=EHomeBlock::Stale;
        return Out;
    }
    Out.Id=Piece->Id;
    Out.Builder=Piece->Builder;
    Out.HostBuilt=Piece->Builder==UHomestead::Host();
    Out.Kind=Piece->Kind;
    Out.Active=Piece->Active;
    Out.DistanceCm=FVector::Distance(Walker->GetPawnViewLocation(),Out.Anchor);
    Out.Verb=HomeIntent::Verb(Out.Kind,Out.Active,ChairReady,Seated);
    const bool NeedsSight=Open ? Out.DistanceCm<=HomeIntent::EditCm :
        Out.Verb!=EHomeVerb::None && !Seated && Out.DistanceCm<=HomeIntent::UseCm;
    const bool Visible=NeedsSight && HomeIntent::ClearSight(*Walker,*Part,Out.Anchor);
    Out.EditBlock=EHomeBlock::Unavailable;
    if (Open && !Moving.IsValid() && !Seated && !Nearby && Selected==Piece->Id && LastWorld==L.World)
    {
        Out.EditBlock=HomeIntent::Reach(Out.DistanceCm,Visible,true);
        if (Out.EditBlock==EHomeBlock::None && !H->CanChange(*Piece)) Out.EditBlock=EHomeBlock::Protected;
    }
    if (Open && Out.Walker!=PreviewWalker) Out.EditBlock=EHomeBlock::Stale;
    Out.RemovalArmed=HomeIntent::Armed(PendingRemoval,Out,GetWorld()->GetTimeSeconds(),RemovalDeadline);
    if (Open || Out.Verb==EHomeVerb::None)
    {
        Out.UseBlock=Open ? EHomeBlock::Busy : EHomeBlock::Unsupported;
        return Out;
    }
    if (Seated) return Out; // ReadHomePose already verified the walker's position.
    Out.UseBlock=HomeIntent::Reach(Out.DistanceCm,Visible,false);
    if (Out.UseBlock!=EHomeBlock::None) return Out;
    if (H->InUse.IsBound() && H->InUse.Execute(Piece->Id)) Out.UseBlock=EHomeBlock::Protected;
    else if (Out.Verb==EHomeVerb::TurnOn && H->Lamps.Num()>=H->LightLimit) Out.UseBlock=EHomeBlock::LightLimit;
    else if (Out.Kind==EHomeKind::Chair || Out.Kind==EHomeKind::Door)
    {
        const auto P=Piece->Local(Local);
        if (!Player || !GetWorld()->GetGameState() || Walker->GetVelocity().SizeSquared()>4.)
            Out.UseBlock=EHomeBlock::Busy;
        else if (H->Uses.ContainsByPredicate([&](const auto& Use){return Use.Id==Piece->Id || Use.Player==Player;}))
            Out.UseBlock=EHomeBlock::Occupied;
        else if (Out.Verb==EHomeVerb::Sit && !Layer->CanExpress()) Out.UseBlock=EHomeBlock::Busy;
        else if (Out.Verb==EHomeVerb::Sit && !HomePhysics::AtSeat(P.X,P.Y,P.Z,Forward|Piece->Facing().Vector()))
            Out.UseBlock=EHomeBlock::AlignSeat;
        else if (Out.Verb==EHomeVerb::Close && !H->Clear(*Piece,false)) Out.UseBlock=EHomeBlock::Occupied;
    }
    return Out;
}

FHomeReply UHomeBuilder::CommitLocal(const FHomeRequest& Request,EHomeAlignment Mode)
{
    const auto Block=LocalAccess();
    if (Block!=EHomeBlock::None) return HomeIntent::Deny(Block);
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextRequest) return HomeIntent::Deny(EHomeBlock::Busy);
    NextRequest=Now+.14;
    const auto Why=Homes()->Apply(*CastChecked<AHorizonController>(GetOwner()),Request,Author,Mode);
    if (!Why.IsEmpty()) return {EHomeOutcome::Rejected,EHomeBlock::HostRejected,Why};
    return HomeIntent::Accept();
}

FHomeReply UHomeBuilder::Interact(const FHomeTarget& Seen)
{
    if (!IsInGameThread()) return HomeIntent::Deny(EHomeBlock::Unavailable);
    if (Seen.UseBlock!=EHomeBlock::None) return HomeIntent::Deny(Seen.UseBlock);
    const auto Current=Inspect();
    if (Current.UseBlock!=EHomeBlock::None) return HomeIntent::Deny(Current.UseBlock);
    if (!HomeIntent::SameTarget(Seen,Current)) return HomeIntent::Deny(EHomeBlock::Stale);
    if (Current.Verb==EHomeVerb::Stand)
    {
        auto* H=Homes();
        auto* Player=Current.Walker->GetPlayerState();
        const int32 Slot=H->Uses.IndexOfByPredicate([&](const FHomeUse& Use)
        {
            return HomeIntent::OwnSeat(Use,Player,Current.Id,Current.SeatStart);
        });
        if (Slot==INDEX_NONE) return HomeIntent::Deny(EHomeBlock::Stale);
        H->Uses.RemoveAt(Slot);
        H->GetOwner()->ForceNetUpdate();
        return HomeIntent::Accept();
    }
    FHomeRequest Request;
    Request.World=Current.World;
    Request.Serial=Current.Serial;
    Request.Action=EHomeAction::Use;
    Request.Kind=Current.Kind;
    Request.Target=Current.Id;
    return CommitLocal(Request);
}

bool UHomeBuilder::Allows(EHomeKind Kind,EHomeAlignment Mode)
{
    if (Kind==EHomeKind::Beam && DeliveredOnly()) return Mode<=EHomeAlignment::Socket;
    return Offers(Kind) && HomeIntent::Allows(HomeRules::Snap(Kind),Kind==EHomeKind::Deck,Mode);
}

EHomeBlock UHomeBuilder::BeginPlacement(EHomeKind Kind)
{
    const auto Access=LocalAccess();
    if (Access!=EHomeBlock::None) return Access;
    if (!Offers(Kind)) return EHomeBlock::Unsupported;
    return Begin(Kind) ? EHomeBlock::None : EHomeBlock::Unavailable;
}

FHomePreview UHomeBuilder::Placement() const
{
    FHomePreview Out;
    if (!IsInGameThread() || !Open) return Out;
    Out.Block=LocalAccess();
    if (Out.Block!=EHomeBlock::None) return Out;
    const auto* H=Homes();
    const auto& L=H->State();
    if (LastWorld!=L.World || Draft.World!=L.World || Draft.Serial!=L.Serial ||
        PreviewWalker.Get()!=CastChecked<AHorizonController>(GetOwner())->GetCharacter())
    {
        Out.Block=EHomeBlock::Stale;
        return Out;
    }
    Out.World=L.World;
    Out.Serial=L.Serial;
    Out.Session=Session;
    Out.Walker=PreviewWalker;
    Out.Kind=Choice;
    Out.Alignment=Alignment;
    Out.Moving=Moving;
    Out.Support=PreviewSupport;
    Out.Socket=PreviewSocket;
    Out.Turn=Draft.Turn;
    Out.Snapped=Good && Alignment!=EHomeAlignment::Free && HomeRules::Snap(Choice) && PreviewSupport.IsValid();
    Out.HasGhost=Ghost.IsValid();
    if (Out.HasGhost) Out.Transform=Ghost->GetActorTransform();
    if (!Good)
    {
        Out.Block=EHomeBlock::InvalidPlacement;
        Out.Reason=Guidance;
    }
    else if (!Out.HasGhost) Out.Block=EHomeBlock::Unavailable;
    else if (Out.Snapped && !Mill)
        Out.SupportPoint=HomeIntent::SupportPoint(Out,L,H->Parts.FindRef(Out.Support).Get(),H->Island().GetActorLocation());
    return Out;
}

EHomeBlock UHomeBuilder::Adjust(const FHomePreview& Seen,EHomeAlignment Mode,int32 Delta)
{
    const auto Now=Placement();
    // Invalid ground must still allow rotation and changing the alignment.
    if (Now.Block!=EHomeBlock::None && Now.Block!=EHomeBlock::InvalidPlacement) return Now.Block;
    if (!HomeIntent::SameDraft(Seen,Now)) return EHomeBlock::Stale;
    if (!Allows(Choice,Mode) || Delta<-1 || Delta>1) return EHomeBlock::Unsupported;
    ++Session;
    Confirm.Invalidate();
    if (Mill)
    {
        Mill->Manual=false;
        if (Delta) Mill->Book.Input(Architect::Action::Turn,Delta);
        if (Alignment!=Mode)
        {
            if (Alignment==EHomeAlignment::Free || Mode==EHomeAlignment::Free)
                Mill->Book.Input(Architect::Action::ToggleFree);
            if (Mode==EHomeAlignment::Socket && !Mill->Book.AlignChecked(Mill->View))
                Mill->Book.Input(Architect::Action::Align);
        }
    }
    Alignment=Mode;
    Angle=uint8((int32(Angle)+24+Delta)%24);
    UpdatePreview();
    return EHomeBlock::None;
}

FHomeReply UHomeBuilder::ConfirmPlacement(const FHomePreview& Seen)
{
    if (!IsInGameThread() || !Open) return HomeIntent::Deny(EHomeBlock::Unavailable);
    if (Seen.Block!=EHomeBlock::None) return {EHomeOutcome::Rejected,Seen.Block,Seen.Reason};
    const auto Before=Placement();
    if (Before.Block!=EHomeBlock::None) return {EHomeOutcome::Rejected,Before.Block,Before.Reason};
    if (!HomeIntent::SamePreview(Seen,Before)) return HomeIntent::Deny(EHomeBlock::Stale);
    UpdatePreview();
    const auto Now=Placement();
    if (Now.Block!=EHomeBlock::None) return {EHomeOutcome::Rejected,Now.Block,Now.Reason};
    if (!HomeIntent::SamePreview(Seen,Now)) return HomeIntent::Deny(EHomeBlock::Stale);
    if (Mill)
    {
        if (!Domain.IsValid() || !Mill->Book.Open() || Mill->Source.Pin()!=Domain->Repair)
            return HomeIntent::Deny(EHomeBlock::Stale);
        auto Confirmed=Mill->Offer;
        Confirmed.AcrossMm=Mill->Book.View().Draft.X;
        const auto Why=Domain->FitRepair(*CastChecked<AHorizonController>(GetOwner()),Confirmed,Mill->Candidate);
        if (!Why.IsEmpty()) return {EHomeOutcome::Rejected,EHomeBlock::HostRejected,Why};
        Cancel();
        return HomeIntent::Accept();
    }
    auto Reply=CommitLocal(Draft,Alignment);
    if (Reply.Outcome==EHomeOutcome::Accepted) Cancel();
    return Reply;
}

EHomeBlock UHomeBuilder::CheckEdit(const FHomeTarget& Seen,FHomeTarget& Current) const
{
    if (Seen.EditBlock!=EHomeBlock::None) return Seen.EditBlock;
    Current=Inspect();
    if (Current.EditBlock!=EHomeBlock::None) return Current.EditBlock;
    return HomeIntent::SameTarget(Seen,Current) ? EHomeBlock::None : EHomeBlock::Stale;
}

EHomeBlock UHomeBuilder::BeginMove(const FHomeTarget& Seen)
{
    FHomeTarget Current;
    const auto Block=CheckEdit(Seen,Current);
    if (Block!=EHomeBlock::None) return Block;
    if (!Domain.IsValid()) return EHomeBlock::Stale;
    const auto* Source=Domain->State().Find(Current.Id);
    if (!Source) return EHomeBlock::Stale;
    Confirm.Invalidate();
    SelectMove(*Source);
    return EHomeBlock::None;
}

FHomeReply UHomeBuilder::Remove(const FHomeTarget& Seen,bool Confirmed)
{
    FHomeTarget Current;
    const auto Block=CheckEdit(Seen,Current);
    if (Block!=EHomeBlock::None) return HomeIntent::Deny(Block);
    if (!Confirmed)
    {
        // Never consume the legacy shortcut's confirmation, or vice versa.
        Confirm.Invalidate();
        PendingRemoval=Current;
        PendingRemoval.Session=++Session;
        RemovalDeadline=GetWorld()->GetTimeSeconds()+2.5;
        return {EHomeOutcome::ConfirmRemoval,EHomeBlock::None,{}};
    }
    if (!Seen.RemovalArmed || !Current.RemovalArmed) return HomeIntent::Deny(EHomeBlock::Stale);
    PendingRemoval={};
    FHomeRequest Request;
    Request.Action=EHomeAction::Remove;
    Request.Kind=Current.Kind;
    Request.World=Current.World;
    Request.Serial=Current.Serial;
    Request.Target=Current.Id;
    auto Reply=CommitLocal(Request);
    if (Reply.Outcome==EHomeOutcome::Accepted) Cancel();
    return Reply;
}
