#pragma once

namespace Tether
{
// Historical input for the isolated drive fixtures only. Field geometry
// and controls consume the pitch of the accepted assembly.
inline constexpr double DrumRadiusCm = 2.8;
// Advisory only. A matching height is not a contact or a load claim.
namespace StemSight
{
enum class Cue : unsigned char { None,Other,Nearer,StepBack,FaceTrunk,Higher,Lower,Band,Covered };
}
enum class EStage : unsigned char { Stowed, Ready, Flight, Seated, Recall };
enum class ECue : unsigned char { None, Fired, Blocked, Glanced, Missed, Caught, Released, Lost, Returned };
enum class EBrakePosition : unsigned char { Open, Metered, Held };
enum class EPawlBeat : unsigned char { Quiet, Wind, Lower, Brake, Stall, EndStop };
// Lever travel in degrees around the installed brake pivot. Controlled
// payout rides the brake, with a visible gap to both mechanical stops.
constexpr double LeverDegrees(EBrakePosition Position,double Load)
{
    return Position==EBrakePosition::Held ? 16. :
        Position==EBrakePosition::Metered ? 2.+9.*Load : -8.;
}

// The controller chooses an owner. The device never reads or binds keys.
enum class EHandUse : unsigned char { Grapple, Interaction, Placement, Gesture };
constexpr bool OtherHandUse(EHandUse Use)
{
    return Use==EHandUse::Interaction || Use==EHandUse::Placement || Use==EHandUse::Gesture;
}

// Input edges belong to one equipment grant. Only the host can consume a
// queued press, using a fresh view. Never carry a shot across a menu or miss.
struct FAction
{
    EStage Mode = EStage::Ready;
    ECue Cue = ECue::None;
    unsigned long long Serial = 0;
    bool Focus = false, Up = false, Held = false, Pending = false;

    bool Loaded() const { return Mode == EStage::Flight || Mode == EStage::Seated; }
    void Notify(ECue What) { Cue = What; ++Serial; }
    void Raise(bool Value)
    {
        Up = Focus && Value;
        if (!Up) Pending = false;
    }
    void SetFocus(bool Value)
    {
        Focus = Value;
        if (!Focus)
        {
            Raise(false);
            Held = false;
        }
    }
    bool Trigger(bool Down)
    {
        if (Down == Held) return false;
        Held = Down;
        if (!Down || !Up || !Focus || Mode != EStage::Ready || Pending) return false;
        Pending = true;
        return true;
    }
};
}
