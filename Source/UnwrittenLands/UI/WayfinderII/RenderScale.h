#pragma once

namespace WayfinderII::RenderScale
{
    // Preserve an imported value until the player actually turns the control.
    constexpr float Step(float Value, int Direction)
    {
        if (!Direction) return Value;
        constexpr float Stops[] = {0.f,75.f,85.f,100.f};
        for (int I=0; I<4; ++I)
            if (Stops[I]==Value) return Stops[(I+(Direction>0 ? 1 : 3))%4];
        return Direction>0 ? 0.f : 100.f;
    }

    enum class EResult { Applied, Changed, Locked, GroupLocked, Rejected };

    template<class TLevels, class TDriver>
    constexpr EResult Apply(float Original, TLevels Draft, TDriver& Driver)
    {
        // SaveSettings persists the whole scalability group, even for a scene-only edit.
        if (!Driver.CanSaveGroups()) return EResult::GroupLocked;
        const auto Live = Driver.Read();
        const float Request = Draft.ResolutionQuality;
        if (Request==Original)
        {
            // An unrelated scene edit must not put back a stale scale.
            Draft.ResolutionQuality=Live.ResolutionQuality;
            Driver.Write(Draft);
            return EResult::Applied;
        }
        if (Live.ResolutionQuality!=Original) return EResult::Changed;
        if (!Driver.Writable()) return EResult::Locked;

        const float Previous = Driver.Percentage();
        Driver.Write(Draft);
        // UE ignores sg.ResolutionQuality=0. Clear the last fixed request in this
        // process only. A fresh process already starts at the project default.
        if (Request==0.f && Driver.Writable()) Driver.SetPercentage(0.f);
        if (Driver.Writable() && Driver.Read().ResolutionQuality==Request && Driver.Percentage()==Request)
            return EResult::Applied;

        Driver.Write(Live);
        if (Driver.Writable() && Driver.Percentage()!=Previous) Driver.SetPercentage(Previous);
        return EResult::Rejected;
    }
}
