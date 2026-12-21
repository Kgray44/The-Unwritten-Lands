#pragma once
#include "../Tether/Action.h"

namespace GrappleMovement
{
// An accepted shot carries a single wind request through flight and grip
// closure. Only a new press toggles it. A cancelled flight never rearms.
class FieldGesture
{
    bool Requested=false;
public:
    void Fire(bool Accepted) { Requested=Accepted; }
    void Toggle() { Requested=!Requested; }
    void Stop() { Requested=false; }
    bool Winding() const { return Requested; }
};

// Practice beam only. A tap seats the hook. Only the continuous press that actually fired it
// can request powered travel. The host still has to admit the load.
class PullGesture
{
    bool Pending=false;
    double HeldSeconds=0.;
public:
    void Start(bool Accepted) { Pending=Accepted; HeldSeconds=0.; }
    void Cancel() { Start(false); }
    bool Waiting() const { return Pending; }
    bool Consume(Tether::EStage Stage,bool StillHeld,double Dt)
    {
        if (!Pending) return false;
        if (!StillHeld || !(Dt>=0. && Dt<=.25) ||
            (Stage!=Tether::EStage::Flight && Stage!=Tether::EStage::Seated))
        {
            Cancel();
            return false;
        }
        HeldSeconds+=Dt;
        if (Stage!=Tether::EStage::Seated || HeldSeconds<.20) return false;
        Cancel();
        return true;
    }
};

enum class Approach { Wind, Lower, Centre, Settle, AtLip, Blocked };
inline constexpr Approach Position(double Above,double Reach,double Side,double Speed)
{
    if (Above<2.) return Approach::Wind;
    if (Above>35.) return Approach::Lower;
    if (!(Reach>=0. && Reach<=88. && Side>=-46. && Side<=46.)) return Approach::Centre;
    if (!(Speed>=0. && Speed<=55.)) return Approach::Settle;
    return Above>=2. && Above<=35. ? Approach::AtLip : Approach::Blocked;
}

// A forward press while attached may be held through the last part of
// the lift. Try collision once. A blocked attempt needs another press.
class DeckGesture
{
    bool Waiting=false;
public:
    void Cancel() { Waiting=false; }
    bool Consume(bool Focus,bool Pressed,bool Held,bool Lower,Approach Where)
    {
        Waiting=Focus && !Lower && (Pressed || (Held && Waiting));
        if (!Waiting || Where!=Approach::AtLip) return false;
        Cancel();
        return true;
    }
};
}
