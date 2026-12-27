#pragma once

#include "Intent.h"
#include "../Quartermaster/DeliveryOffer.h"

namespace Touchstone
{
// Owner adapters. Keep the original, full domain witness beside the opaque
// object handle. The controller supplies unique handles for the current sweep.
template<class HomeTarget>
Candidate HomeChoice(Id Object, const HomeTarget& H, double Aim, Hand Occupied, Id SeatTicket = 0)
{
    Verb Action{};
    switch (H.Verb)
    {
    case EHomeVerb::Open: Action = Verb::Open; break;
    case EHomeVerb::Close: Action = Verb::Close; break;
    case EHomeVerb::Sit: Action = Verb::Sit; break;
    case EHomeVerb::Stand: Action = Verb::Stand; break;
    default: return {};
    }
    if (H.Serial <= 0 || !H.Id.IsValid() || !H.World.IsValid() || !H.Builder.IsValid()) return {};
    const bool Door = Action == Verb::Open || Action == Verb::Close;
    Hand Need = Door ? Spare(Occupied, Hand::Right) : Hand::None;
    if (Door && Need == Hand::None) Need = Hand::Right;
    const auto Why = H.UseBlock;
    const bool Known = Why == EHomeBlock::None || Why == EHomeBlock::TooFar ||
        Why == EHomeBlock::Obstructed || Why == EHomeBlock::Occupied || Why == EHomeBlock::AlignSeat;
    return {{Object, Id(H.Serial), Action, SeatTicket}, Aim, H.DistanceCm, Need,
            Why != EHomeBlock::Obstructed, Known, Why == EHomeBlock::Occupied, Why != EHomeBlock::AlignSeat};
}

// UHomeBuilder::Interact rechecks the snapshot inside its own transaction.
// Never turn an authority refusal into a fallback gesture or a second Use.
template<class Builder, class HomeTarget>
bool SubmitHome(const Request& R, const Context& Live, Builder& Owner, Id Object,
                const HomeTarget& Painted, Id LiveSeatTicket = 0)
{
    const auto Fresh = Owner.Inspect();
    if (Painted.UseBlock != EHomeBlock::None || Fresh.UseBlock != EHomeBlock::None ||
        !HomeIntent::SameTarget(Painted, Fresh) ||
        Validate(R, Live, HomeChoice(Object, Fresh, 1., Live.Busy, LiveSeatTicket)) != Block::None) return false;
    return Owner.Interact(Painted).Outcome == EHomeOutcome::Accepted;
}

// Quartermaster's bank has one two-hand loose crate. Deliver only at the
// cradle. A belt coil is not a held object and the pad is not a free drop.
inline Candidate CrateChoice(Id Object, const Quartermaster::State& State,
                             const Quartermaster::DeliveryFocus& F, Id Frame,
                             double Aim, double BodyCm, bool Clear)
{
    using namespace Quartermaster;
    const auto Offer = PresentDelivery(State, F, Frame);
    if (!Offer.Visible || (Offer.Action != Operation::PickUp && Offer.Action != Operation::Deliver)) return {};
    const bool Pick = Offer.Action == Operation::PickUp;
    return {{Object, Offer.Revision, Pick ? Verb::Take : Verb::SetDown, Offer.Fixture},
        Aim, BodyCm, Pick ? Hand::Both : Hand::None, Clear, true, !F.Facts.TargetClear, true};
}

inline Hand Carried(const Quartermaster::State& S)
{
    return S.Crate == Quartermaster::Support::Hands ? Hand::Both : Hand::None;
}

// Gesture selection stays with Traverse. Return only the available limb.
// Losing that limb cancels the gesture rather than moving the held object.
inline Hand GestureHand(Hand Busy, Hand Preferred, Hand Locked = Hand::None)
{
    if (Locked == Hand::None) return Spare(Busy, Preferred);
    return Locked != Hand::Both && Free(Busy, Locked) ? Locked : Hand::None;
}
}
