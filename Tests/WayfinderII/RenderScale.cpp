#include "../../Source/UnwrittenLands/UI/WayfinderII/RenderScale.h"

namespace
{
    using namespace WayfinderII::RenderScale;
    struct FLevels { float ResolutionQuality; int Scene=2; };

    // Mirror the UE 5.9 callback. A saved zero alone cannot clear a live override.
    struct FDriver
    {
        FLevels Live{0.f};
        float Screen=0.f;
        bool Allow=true, IgnoreFixed=false, ExternalGroup=false;
        int Writes=0;
        constexpr bool CanSaveGroups() const { return !ExternalGroup; }
        constexpr bool Writable() const { return CanSaveGroups() && Allow; }
        constexpr FLevels Read() const { return Live; }
        constexpr float Percentage() const { return Screen; }
        constexpr void SetPercentage(float Value) { ++Writes; Screen=Value; }
        constexpr void Write(FLevels Draft)
        {
            ++Writes;
            if (Draft.ResolutionQuality!=Live.ResolutionQuality && Draft.ResolutionQuality && !IgnoreFixed)
                Screen=Draft.ResolutionQuality;
            Live=Draft;
        }
    };

    constexpr bool CheckScale()
    {
        FDriver D;
        auto Draft=D.Read();
        Draft.ResolutionQuality=Step(Draft.ResolutionQuality,-1);
        if (Draft.ResolutionQuality!=100.f || D.Writes || D.Screen) return false;
        Draft=D.Read(); // Cancel
        if (Draft.ResolutionQuality!=0.f) return false;
        constexpr float Sequence[]={75.f,85.f,100.f,0.f};
        for (float Expected : Sequence)
        {
            const auto Old=D.Read().ResolutionQuality;
            Draft.ResolutionQuality=Step(Old,1);
            if (Draft.ResolutionQuality!=Expected || Step(Expected,-1)!=Old) return false;
            if (Apply(Old,Draft,D)!=EResult::Applied || D.Screen!=Expected) return false;
            FDriver Restart;
            Restart.Write(D.Read());
            if (Restart.Screen!=Expected || Restart.Read().ResolutionQuality!=Expected) return false;
        }
        D.Allow=false;
        const int Before=D.Writes;
        if (Apply(0.f,FLevels{75.f},D)!=EResult::Locked || D.Writes!=Before) return false;
        D.ExternalGroup=true;
        if (Apply(0.f,FLevels{0.f,3},D)!=EResult::GroupLocked || D.Writes!=Before) return false;
        D.ExternalGroup=false;
        if (Apply(0.f,FLevels{0.f,3},D)!=EResult::Applied || D.Read().Scene!=3 || D.Screen) return false;
        D.Allow=true;
        D.IgnoreFixed=true;
        if (Apply(0.f,FLevels{85.f,2},D)!=EResult::Rejected || D.Read().Scene!=3 || D.Screen) return false;
        D.IgnoreFixed=false;
        D.Write({72.5f});
        if (Apply(0.f,FLevels{100.f},D)!=EResult::Changed || D.Screen!=72.5f) return false;
        if (Apply(0.f,FLevels{0.f,3},D)!=EResult::Applied || D.Read().Scene!=3 || D.Screen!=72.5f) return false;
        return Step(72.5f,1)==0.f && Step(72.5f,-1)==100.f && Step(72.5f,0)==72.5f;
    }
    static_assert(CheckScale());
}
