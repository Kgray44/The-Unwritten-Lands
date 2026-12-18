#pragma once

#include <cstdint>

namespace Identity
{
// Local to the owning guest. A submission and the visual state it names
// can travel on different actor components. Never replicate this tracker.
struct FGuestFit
{
    enum class EState { Current, Applying, SavedOnly };
    std::uint32_t Code=0;
    double Sent=0.;
    bool Declined=false;
    bool Confirmed=false;

    void Submit(std::uint32_t Selection,double Now)
    {
        Code=Selection;
        Sent=Now;
        Declined=false;
        Confirmed=false;
    }

    bool Refuse(std::uint32_t Selection)
    {
        if (!Code || Code!=Selection || Confirmed) return false;
        Declined=true;
        return true;
    }

    EState Observe(double Now,bool Matching)
    {
        if (!Code) return EState::Current;
        // Do not offer another save in the authority's 150 ms rate window.
        if (!Declined && Now-Sent<.15) return EState::Applying;
        if (Matching)
        {
            Confirmed=true;
            return EState::Current;
        }
        // Keep the last confirmed code so an authority-side replacement
        // is recognisable on reentry. Silence is never a rejection.
        return Declined || Confirmed ? EState::SavedOnly : EState::Applying;
    }
};
}
