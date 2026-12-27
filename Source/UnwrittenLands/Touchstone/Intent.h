#pragma once

#include "../Homestead/HomeIntent.h"
#include "../UI/WayfinderII/FieldOffer.h"
#include <cstdint>
#include <span>

namespace Touchstone
{
// Opaque, non-recycled handles supplied by the owner for this world session.
// Never use a display name, array position or truncated GUID as a handle.
using Id = std::uint64_t;
struct Peer
{
    Id Identity{}, Connection{};
    bool Valid() const { return Identity && Connection; }
    bool operator==(const Peer&) const = default;
};

enum class Hand : unsigned char { None, Left, Right, Both };
constexpr bool Free(Hand Busy, Hand Need)
{
    return Busy <= Hand::Both && Need <= Hand::Both && !(unsigned(Busy) & unsigned(Need));
}
constexpr Hand Spare(Hand Busy, Hand Preferred)
{
    if (Preferred != Hand::Left && Preferred != Hand::Right) return Hand::None;
    const Hand Other = Preferred == Hand::Left ? Hand::Right : Hand::Left;
    return Free(Busy, Preferred) ? Preferred : Free(Busy, Other) ? Other : Hand::None;
}

enum class Verb { None, Open, Close, Take, SetDown, Sit, Stand };
enum class Block { None, Changed, Unavailable, Nearer, Obstructed, Occupied, Hands, Fit };
struct Target
{
    Id Object{}, Revision{};
    Verb Action{};
    Id Slot{}; // grip, seat generation or placement socket
    bool operator==(const Target&) const = default;
};
struct Candidate
{
    Target Key;
    double AimDot{}, BodyCm{};
    Hand Needs{};
    bool Clear{}, Allowed{}, Occupied{}, Fits{};
};
struct Context
{
    Id World{};
    Peer Actor;
    Id Epoch{}; // bump on camera, focus, modal, mapping or possession discontinuity
    Id Held{}, OwnSeat{};
    Hand Busy{};
    bool OwnsUse{}, FirstPerson{};
    bool operator==(const Context&) const = default;
};
struct Prompt
{
    Target Key{};
    Block Issue = Block::Changed;
    Hand Grip{};
    bool Ready() const { return Issue == Block::None; }
};

constexpr const char* Hint(Prompt P)
{
    if (!P.Key.Object) return "";
    switch (P.Issue)
    {
    case Block::Nearer: return "Move closer";
    case Block::Obstructed: return "Move into clear view";
    case Block::Occupied: return "In use";
    case Block::Hands: return "Free a hand";
    case Block::Fit: return "Make room";
    case Block::Changed: return "Aim again";
    case Block::None: break;
    default: return "Unavailable";
    }
    switch (P.Key.Action)
    {
    case Verb::Open: return "Open door";
    case Verb::Close: return "Close door";
    case Verb::Take: return "Pick up crate";
    case Verb::SetDown: return "Set crate on bench";
    case Verb::Sit: return "Sit on chair";
    case Verb::Stand: return "Stand";
    default: return "";
    }
}

inline Block Check(const Context& C, const Candidate& Item)
{
    const auto& K = Item.Key;
    if (!C.World || !C.Actor.Valid() || !C.Epoch || !C.OwnsUse || !K.Object ||
        K.Action <= Verb::None || K.Action > Verb::Stand) return Block::Unavailable;
    // Stand only needs the owner's exact live ticket. No gaze, empty hand or
    // renewed visiting rights required. The seat owner chooses a safe exit.
    if (K.Action == Verb::Stand)
        return K.Slot && K.Slot == C.OwnSeat ? Block::None : Block::Changed;
    if (!Item.Allowed || (K.Action == Verb::Sit && C.OwnSeat) ||
        (K.Action == Verb::SetDown && (!C.Held || C.Held != K.Object))) return Block::Unavailable;
    if (HomeIntent::Reach(Item.BodyCm, Item.Clear, false) == EHomeBlock::TooFar) return Block::Nearer;
    if (!Item.Clear) return Block::Obstructed;
    if (Item.Occupied) return Block::Occupied;
    if (!Item.Fits) return Block::Fit;
    if (!Free(C.Busy, Item.Needs) || (K.Action == Verb::Take && Item.Needs == Hand::None))
        return Block::Hands;
    return Block::None;
}

// Keep a separate exit visible even while choosing an alternative. Never
// reinterpret the failed alternative as a press of Stand.
inline Prompt OwnExit(const Context& C, std::span<const Candidate> Sweep)
{
    for (const auto& Item : Sweep)
        if (Item.Key.Action == Verb::Stand && Check(C, Item) == Block::None)
            return {Item.Key, Block::None, Item.Needs};
    return {};
}

// Supply only the current short sweep plus held/exit actions. An explicitly
// selected but blocked object explains why. It cannot operate a neighbour.
inline Prompt Choose(const Context& C, std::span<const Candidate> Sweep,
                     Target Previous = {}, Id Selected = 0)
{
    Prompt Best;
    double Score = -10.;
    for (const auto& Item : Sweep)
    {
        const auto& K = Item.Key;
        if (!K.Object || (Selected && K.Object != Selected)) continue;
        const bool Exit = K.Action == Verb::Stand && K.Slot && K.Slot == C.OwnSeat;
        if (!Exit && !(Item.AimDot >= .80 && Item.AimDot <= 1.)) continue;
        const Block Why = Check(C, Item);
        // Direct hits and deliberate choices keep their refusal. Otherwise
        // prefer reachable actions. The incumbent gets a small dead band.
        const double Rank = Exit ? 4. : (Item.AimDot >= .998 ? 2. :
            Why == Block::None ? 1. : 0.) + Item.AimDot
            - (Item.BodyCm >= 0. && Item.BodyCm <= HomeIntent::UseCm ? Item.BodyCm : HomeIntent::UseCm)*.0001
            + (K == Previous ? .015 : 0.);
        if (Rank > Score || (Rank == Score && K.Object < Best.Key.Object))
        {
            Score = Rank;
            Best = {K, Why, Item.Needs};
        }
    }
    // Ambiguous handles are a producer error. Do not guess between two
    // physical targets, even with an explicit selection.
    if (Best.Key.Object)
    {
        bool Found = false;
        for (const auto& Item : Sweep)
        {
            if (Item.Key.Object != Best.Key.Object) continue;
            if (Found) return {Best.Key, Block::Changed};
            Found = true;
        }
    }
    return Best;
}

struct Request
{
    Id Command{};
    Context Origin;
    Target Key;
    Hand Grip{};
};

// Resolve again on the authority game thread, at admission AND irreversible
// contact. The owner, not the prompt, reserves and commits the exact command.
// Pass a newly sampled body trace and the actor resolved from the connection.
inline Block Validate(const Request& R, const Context& Live, const Candidate& Actual)
{
    if (!R.Command || R.Origin != Live || R.Key != Actual.Key || R.Grip != Actual.Needs) return Block::Changed;
    return Check(Live, Actual);
}

enum class Edge { Pass, Suppress, Locked };
template<class KeyType>
class UseFocus
{
    Context Seen{};
    Prompt Painted{};
    KeyType Bound{};
    Id Frame{}, Selection{};
    Request Pending{};
public:
    void Cancel() { *this = {}; }

    // Call only for a drawn target. A hold cannot repaint a different verb.
    Prompt Draw(Id Now, KeyType Binding, const Context& C, std::span<const Candidate> Sweep, Id Selected = 0)
    {
        if (Pending.Command)
        {
            if (Binding == Bound && Selected == Selection && Track(C, Sweep)) return Painted;
            Cancel();
            return {};
        }
        Painted = C.OwnsUse ? Choose(C, Sweep, C == Seen ? Painted.Key : Target{}, Selected) : Prompt{};
        Seen = C;
        Bound = Binding;
        Frame = Now;
        Selection = Selected;
        return Painted;
    }

    Edge Press(Id Now, KeyType Physical, KeyType CurrentBinding, Id Command,
               const Context& C, std::span<const Candidate> Sweep)
    {
        if (Physical != Bound && Physical != CurrentBinding) return Edge::Pass;
        if (Pending.Command) return Edge::Suppress;
        using Offer = WayfinderII::FieldOffer;
        const Offer Router{Frame, Painted.Key.Object != 0, false, Painted.Ready()};
        const auto Route = Router.Check(Now, false, true, false, C == Seen);
        if (Route == Offer::Route::Pass) return Edge::Pass;
        if (!Frame || !Command || Physical != Bound || CurrentBinding != Bound || Route != Offer::Route::Submit)
        {
            Cancel();
            return Edge::Suppress;
        }
        Pending = {Command, Seen, Painted.Key, Painted.Grip};
        return Track(C, Sweep) ? Edge::Locked : Edge::Suppress;
    }

    bool Track(const Context& C, std::span<const Candidate> Sweep)
    {
        const auto Fresh = Choose(C, Sweep, Painted.Key, Selection);
        if (!Pending.Command || C != Seen || !Fresh.Ready() || Fresh.Key != Painted.Key || Fresh.Grip != Painted.Grip)
        {
            Cancel();
            return false;
        }
        return true;
    }

    // Tap may finish in the same input pass. Toggle confirmation and release
    // also consume this lock once. Never fall through after a suppressed edge.
    Request Finish(KeyType Physical, KeyType CurrentBinding, const Context& C, std::span<const Candidate> Sweep)
    {
        Request Out{};
        if (Bound == Physical && Bound == CurrentBinding && Track(C, Sweep)) Out = Pending;
        Cancel();
        return Out;
    }
};
}
