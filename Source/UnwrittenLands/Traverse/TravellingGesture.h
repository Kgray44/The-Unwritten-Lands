#pragma once

#include <cmath>

namespace Traverse
{
// Same two-bit mask as Touchstone. This is a read of custody, never a transfer.
enum class Hand : unsigned char { None, Left, Right, Both };

constexpr Hand WaveHand(Hand Busy, Hand Locked = Hand::None)
{
    if (Busy >= Hand::Both || Locked >= Hand::Both) return Hand::None;
    if (Locked != Hand::None) return Locked == Busy ? Hand::None : Locked;
    return Busy == Hand::Right ? Hand::Left : Hand::Right;
}

inline bool WalkPace(double Speed, double WalkLimit)
{
    return std::isfinite(Speed) && Speed >= 0. && std::isfinite(WalkLimit) &&
        WalkLimit > 0. && Speed <= WalkLimit + 1.; // allow velocity quantization in cm/s
}

// Field bindings send a pressed edge, never raw keys or a repeating axis.
// A held press across a focus change cannot turn into a delayed action.
enum class Action { None, Wave, Sit, Cancel, Vault };
struct Press
{
    bool Held = false;

    Action Update(Action Requested, bool Down, bool FieldFocus)
    {
        const bool Fresh = Down && !Held;
        Held = Down;
        return Fresh && FieldFocus ? Requested : Action::None;
    }
};

// Both the quick path and the wheel use the real ticketed Hands adapter.
// In particular a late Cancel is never permission to decline an invitation.
template<class Hands, class Ticket>
bool QuickExpression(Hands& Owner, Action Requested, Action Active, const Ticket& Observed)
{
    if (Requested == Action::Cancel || (Active != Action::None && Requested == Active))
    {
        if (Active == Action::Sit) return Owner.RequestStand(Observed);
        return Active == Action::Wave && Owner.EndExpression(Observed);
    }
    if (Active != Action::None) return false;
    if (Requested == Action::Sit) return Owner.RequestSit();
    return Requested == Action::Wave && Owner.RequestWave();
}
}
