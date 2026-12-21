#pragma once

namespace WayfinderII
{
// A consumed mouse press never enters PlayerInput as a shutter, fire or E key.
// Dispatch the recorded edges once the controller has the current camera pose.
struct CablePointer
{
    struct Sample {bool Start=false,Down=false,End=false,Conflict=false;};
    Sample Pending;
    bool Captured=false;
    constexpr bool Press(bool eligible)
    {
        // Another click before dispatch cannot replace the completed gesture
        // or cancel the whole run. Consume its release without adding a point.
        if (Pending.End)
        {
            Captured=true;
            return true;
        }
        if (Captured)
        {
            Pending.Conflict=true;
            Captured=true;
            return true;
        }
        if (!eligible) return false;
        Captured=true;
        Pending.Start=Pending.Down=true;
        return true;
    }
    constexpr bool Release()
    {
        if (!Captured) return false;
        Captured=false;
        Pending.End=Pending.End || Pending.Down;
        Pending.Down=false;
        return true;
    }
    constexpr Sample Read()
    {
        const auto Out=Pending;
        Pending={false,Pending.Down};
        return Out;
    }
    // Eat the matching physical release even after a modal or cancellation.
    constexpr void Cancel() {Pending={};}
};
}
