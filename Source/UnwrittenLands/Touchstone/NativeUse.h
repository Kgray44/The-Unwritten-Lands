#pragma once

#include "FieldActions.h"
#include "Seated.h"
#include "../Homestead/HomePose.h"
#include "Engine/GameInstance.h"
#include "../Camera/GazeInteraction.h"
#include "../Character/ExplorerHands.h"
#include "../Equipment/FieldAccess.h"
#include "../Homestead/Homestead.h"
#include "../Quartermaster/QuartermasterDeliveryComponent.h"
#include "../UI/WayfinderHUD.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "Components/PrimitiveComponent.h"

namespace Touchstone
{
// Borrowed by Wayfinder's existing field prompt after device/placement
// arbitration. No new key binding, polling component, widget or RPC.
// Consume only the actually painted cue. Hide invalid cues on the same frame.
struct FUseCue
{
    Prompt Offer{};
    FVector Anchor = FVector::ZeroVector;
    FKey Physical;
    FString Label;
    Prompt Exit{}; // separate action, even while an alternative has focus
};

// A fresh focused part from the bank's own collision / socket read. Do not
// re-use its independent practice prompt or route a second press to it.
struct FLooseSource
{
    Id Object{};
    TWeakObjectPtr<UQuartermasterDeliveryComponent> Delivery;
    TWeakObjectPtr<UPrimitiveComponent> Part;
    Quartermaster::DeliveryFocus Focus{};
    FVector Anchor = FVector::ZeroVector;
};

struct FFieldSample
{
    Context Local;
    FKey Binding;
    FHomeTarget Home;
    FLooseSource Loose;
    std::array<Candidate, 2> Sweep{};

    // The owner supplies the live equipment/seat snapshot and unique handles
    // for this possession, plus a remapped pad key only on the controller path.
    template<class Builder>
    static FFieldSample Read(AHorizonController& PC, Context Input, FKey PadUse,
                             Builder& Homes, Id HomeObject, const FLooseSource& Source)
    {
        if (!IsInGameThread() || !Input.OwnsUse || !IsValid(&PC)) return {};
        auto* HUD = Cast<AWayfinderHUD>(PC.GetHUD());
        auto* Body = PC.GetCharacter();
        const auto Lens = FFieldAccess::Read(PC);
        if (!IsValid(HUD) || !IsValid(Body) || PC.GetViewTarget() != Body || PC.IsPaused() ||
            PC.bShowMouseCursor || PC.IsMoveInputIgnored() || Lens.BlocksNewInteraction() ||
            Lens.HideHUD || HUD->GuideOpen || HUD->ConstructionActive() || HUD->DeviceActive() ||
            HUD->IsFieldMenuOpen() || HUD->IsGestureWheelOpen()) return {};
        const auto Walk = PC.LocalWalkState();
        if (!Walk.bReady || Walk.bShowcase || (PadUse.IsValid() && !PadUse.IsGamepadKey())) return {};

        FFieldSample Out;
        Out.Binding = PadUse.IsValid() ? PadUse : PC.BoundKey(EKeys::E);
        Out.Local = Input;
        Out.Local.FirstPerson = PC.FirstPersonWalk();
        Out.Home = Homes.Inspect();
        FVector Eye, Ray;
        if (const auto* Rig = UFreeGazeCamera::Find(&PC); IsValid(Rig) && !Rig->IsDisabled())
        {
            if (!GazeInteraction::Centre(PC, Eye, Ray)) return {}; // includes camera cuts
        }
        else
        {
            FRotator Aim;
            PC.GetPlayerViewPoint(Eye, Aim);
            Ray = Aim.Vector();
        }
        if (Eye.ContainsNaN() || !Ray.IsNormalized()) return {};
        const auto Alignment = [&](const FVector& Point) { return (Point-Eye).GetSafeNormal() | Ray; };
        // NearbyRest is behind the walker by design. Homestead already
        // validated the capsule and facing. Rank it below direct aim.
        const auto ReadHome = [&]
        {
            if (Out.Home.Walker.Get() != Body) return Candidate{};
            double Aim = Alignment(Out.Home.Anchor);
            if (Out.Home.Verb == EHomeVerb::Sit && Out.Home.UseBlock == EHomeBlock::None)
                Aim = FMath::Max(Aim, .80);
            return HomeChoice(HomeObject, Out.Home, Aim, Out.Local.Busy, Input.OwnSeat);
        };
        Out.Sweep[0] = ReadHome();

        auto* Delivery = Source.Delivery.Get();
        auto* Part = Source.Part.Get();
        if (!Delivery || !Part || Part->GetOwner() != Delivery->GetOwner() || !Body->HasAuthority() ||
            Part->GetWorld() != PC.GetWorld() || Source.Anchor.ContainsNaN() ||
            PC.GetNetMode() != NM_Standalone || Source.Focus.Actor != Body->GetUniqueID() ||
            !IsValid(Part->GetOwner()) || Source.Focus.Fixture != Part->GetOwner()->GetUniqueID()) return Out;
        const auto& State = Delivery->Snapshot();
        if (Carried(State) == Hand::Both)
        {
            if (Input.Held && Input.Held != Source.Object) return {};
            Out.Local.Held = Source.Object;
            Out.Local.Busy = Hand::Both;
            Out.Sweep[0] = ReadHome();
        }
        const FVector Reach = Body->GetPawnViewLocation();
        FCollisionQueryParams Params(SCENE_QUERY_STAT(TouchstoneUse), false, Body);
        auto Clear = [&](const FVector& From)
        {
            FHitResult Hit;
            return !PC.GetWorld()->LineTraceSingleByChannel(Hit, From, Source.Anchor, ECC_Visibility, Params)
                || Hit.GetComponent() == Part;
        };
        Out.Loose = Source;
        Out.Sweep[1] = CrateChoice(Source.Object, State, Source.Focus, GFrameCounter,
            Alignment(Source.Anchor), FVector::Distance(Reach, Source.Anchor), Clear(Reach) && Clear(Eye));
        return Out;
    }
};

class FFieldRoute
{
    UseFocus<FKey> Focus;
    FHomeTarget Home;
    FLooseSource Loose;
    bool Held{};
public:
    void Cancel()
    {
        Focus.Cancel();
        Home = {};
        Loose = {};
        Held = false;
    }

    FUseCue Draw(AHorizonController& PC, const FFieldSample& Frame, Id Selected = 0)
    {
        if (!Frame.Binding.IsValid()) { Cancel(); return {}; }
        const auto Pick = Focus.Draw(GFrameCounter, Frame.Binding, Frame.Local, Frame.Sweep, Selected);
        const auto Exit = OwnExit(Frame.Local, Frame.Sweep);
        if (!Pick.Key.Object)
        {
            Cancel();
            FUseCue Silent;
            Silent.Exit = Exit;
            return Silent;
        }
        const bool IsCrate = Pick.Key.Action == Verb::Take || Pick.Key.Action == Verb::SetDown;
        if (!Held)
        {
            Home = Frame.Home;
            Loose = Frame.Loose;
        }
        const FString Glyph = Frame.Binding.IsGamepadKey() ?
            Frame.Binding.GetDisplayName(false).ToString() : PC.KeyLabel(EKeys::E);
        const TCHAR* Name = IsCrate ? TEXT("Crate") :
            (Pick.Key.Action == Verb::Sit || Pick.Key.Action == Verb::Stand) ? TEXT("Chair") : TEXT("Door");
        const FString Prefix = Pick.Ready() ? Glyph : FString(Name);
        return {Pick, IsCrate ? Loose.Anchor : Home.Anchor, Frame.Binding,
                Prefix + TEXT("    ") + UTF8_TO_TCHAR(Hint(Pick)), Exit};
    }

    Edge Press(const FFieldSample& Fresh, FKey Physical, Id Command)
    {
        const auto Result = Focus.Press(GFrameCounter, Physical, Fresh.Binding, Command, Fresh.Local, Fresh.Sweep);
        if (Result == Edge::Locked) Held = true;
        return Result;
    }

    // Re-sample immediately on tap/confirmation. Submit only on the local
    // authority supported by these two adapters. Peer requests remain Core's.
    template<class Builder>
    bool Commit(const FFieldSample& Fresh, FKey Physical, Builder& Homes)
    {
        const Request R = Focus.Finish(Physical, Fresh.Binding, Fresh.Local, Fresh.Sweep);
        Held = false;
        if (!R.Command) return false;
        if (R.Key.Action != Verb::Take && R.Key.Action != Verb::SetDown)
            return SubmitHome(R, Fresh.Local, Homes, Fresh.Sweep[0].Key.Object, Home, Fresh.Local.OwnSeat);
        const auto& Now = Fresh.Loose;
        auto* Owner = Now.Delivery.Get();
        if (!Owner || Owner != Loose.Delivery.Get() || !Now.Part.IsValid() || Now.Part != Loose.Part ||
            Now.Focus.Actor != Loose.Focus.Actor || Now.Focus.Target != Loose.Focus.Target ||
            Validate(R, Fresh.Local, Fresh.Sweep[1]) != Block::None) return false;
        const auto Op = R.Key.Action == Verb::Take ? Quartermaster::Operation::PickUp : Quartermaster::Operation::Deliver;
        return Owner->Submit({R.Command, R.Key.Revision, Op}, Now.Focus.Facts) == Quartermaster::Result::Applied;
    }
};

// Resolve the already accepted seat. Ground and chair generations are
// intentionally different. No client can supply an anchor or extend a sit.
struct FRestWitness
{
    FGuid Ground;
    double Start{};
    bool Matches(ACharacter& Walker) const
    {
        if (!IsInGameThread() || !Walker.HasAuthority()) return false;
        if (!Ground.IsValid())
        {
            FHomePose Chair;
            return ReadHomePose(Walker, Chair) && Chair.Action == 1 && Chair.StartSeconds == Start;
        }
        const auto* Pose = Walker.FindComponentByClass<UExplorerExpression>();
        return IsValid(Pose) && Pose->Expression.Gesture == EExplorerGesture::Sit &&
            Pose->Expression.Ticket == Ground && Pose->Expression.StartSeconds == Start &&
            Pose->HasSeatSupport();
    }

    // Embodiment's optional page layer. Never call PreviewReading or
    // translate a mesh failure into ownership, a stand or a page change.
    template<class Expression, class Cue>
    bool Present(Expression& Layer, const Cue& Reading) const
    {
        if constexpr (requires { Layer.PresentReading(Ground, Start, Reading); })
            return Layer.PresentReading(Ground, Start, Reading);
        return false;
    }
};

// Existing ground sits have their own exact expression ticket. Do not use a
// greeting cancellation to stand. A true return here means submitted only.
inline bool StandFromGround(ACharacter& Walker, FGuid Seen)
{
    auto* Hands = Walker.FindComponentByClass<UExplorerHands>();
    auto* Pose = Walker.FindComponentByClass<UExplorerExpression>();
    return IsValid(Hands) && IsValid(Pose) && Pose->Expression.Gesture == EExplorerGesture::Sit &&
        Seen.IsValid() && Pose->Expression.Ticket == Seen && Hands->RequestStand(Seen);
}
}
