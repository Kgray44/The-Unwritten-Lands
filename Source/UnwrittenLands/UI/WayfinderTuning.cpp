#include "WayfinderMenu.h"
#include "Engine/World.h"

// Only settings consumed by the running simulation. No property writes by
// name, no recipe edits, no player speed changes and no changes in network play.
void SWayfinderMenu::Tuning()
{
#if !UE_BUILD_SHIPPING
    Kicker = TEXT("DEVELOPER     /     SOLO");
    Title = TEXT("World tuning");
    AIsland* World = Session->Island();
    if (!World || !World->Ready || !World->HasAuthority() || World->GetNetMode()!=NM_Standalone)
    {
        Detail = TEXT("Available after landing in solo play.");
        Add(TEXT("Back"), [this]{ Back(); });
        return;
    }
    struct FKnob
    {
        int32 Group;
        const TCHAR* Name;
        float AIsland::*Member;
        float Low, High, Step;
        const TCHAR* Unit;
    };
    static const TCHAR* Groups[] = {TEXT("Waves & spray"),TEXT("Wind front"),TEXT("Light & transitions")};
    static const FKnob Knobs[] = {
        {0,TEXT("Swell gain"),&AIsland::SwellGain,0,2,.05f,TEXT("")},
        {0,TEXT("Choppiness"),&AIsland::Choppiness,0,1,.05f,TEXT("")},
        {0,TEXT("Spray density"),&AIsland::SprayDensity,0,2,.1f,TEXT("")},
        {0,TEXT("Spray onset"),&AIsland::SprayOnset,2,18,.5f,TEXT(" m/s")},
        {1,TEXT("Wind multiplier"),&AIsland::WindMultiplier,1,3,.1f,TEXT(" ×")},
        {1,TEXT("Swell multiplier"),&AIsland::SwellMultiplier,1,2,.05f,TEXT(" ×")},
        {1,TEXT("Wind rise"),&AIsland::WindRiseSeconds,3,120,1,TEXT(" s")},
        {1,TEXT("Swell rise"),&AIsland::SwellRiseSeconds,3,180,1,TEXT(" s")},
        {1,TEXT("Cloud drift"),&AIsland::CloudDrift,0,5,.1f,TEXT(" ×")},
        {2,TEXT("Evening elevation"),&AIsland::EveningElevation,3,30,1,TEXT("°")},
        {2,TEXT("Evening turn"),&AIsland::EveningTurn,-180,180,5,TEXT("°")},
        {2,TEXT("Daylight transition"),&AIsland::EveningSeconds,1,90,1,TEXT(" s")},
        {2,TEXT("Moonlight"),&AIsland::MoonLux,0,2,.01f,TEXT(" lx")},
        {2,TEXT("Profile transition"),&AIsland::TransitionSeconds,1,180,1,TEXT(" s")},
        {2,TEXT("Wind adjustment"),&AIsland::WindAdjustmentSeconds,.25f,30,.25f,TEXT(" s")}
    };
    if (TuningGroup < 0)
    {
        Detail = TEXT("Adjust this solo session. Each section can restore the values it started with. Nothing is written to your world.");
        for (int32 I=0; I<UE_ARRAY_COUNT(Groups); ++I)
            Add(Groups[I],[this,I]{ TuningGroup=I; Show(Page); });
    }
    else
    {
        Title = Groups[TuningGroup];
        Detail = TuningGroup==0 ? TEXT("Resume to see the ocean respond. Weather profiles control their own swell.")
            : TuningGroup==1 ? TEXT("For ordinary wind fronts. Profiles have their own wind. Weather resumes when you return.")
            : TEXT("Transition times affect the next change. Evening controls apply outside weather profiles.");
        auto Allowed = [this](AIsland* Current){
            return Current && Current->Ready && Current->GetNetMode()==NM_Standalone && Current->HasAuthority() &&
                Session->PC.IsValid() && Session->PC->IsLocalController() && Session->PC->HasAuthority();
        };
        for (const auto& K : Knobs)
        {
            if (K.Group!=TuningGroup) continue;
            const float Value = World->*K.Member;
            Session->TuningDefaults.FindOrAdd(K.Name,Value);
            const FString Display = FString::SanitizeFloat(FMath::RoundToFloat(Value*100.f)/100.f) +
                K.Unit;
            Choice(K.Name,[this,Allowed,K](int32 D){
                AIsland* Island = Session->Island();
                if (!Allowed(Island)) return;
                float& Current = Island->*K.Member;
                Current = FMath::Clamp(Current + D*K.Step,K.Low,K.High);
                Show(Page,Focus);
            },Display);
        }
        Add(TEXT("Restore section"), [this,Allowed]{
            AIsland* Island = Session->Island();
            if (!Allowed(Island)) return;
            for (const auto& K : Knobs)
                if (K.Group==TuningGroup)
                    if (const float* Original = Session->TuningDefaults.Find(K.Name)) Island->*K.Member = *Original;
            Show(Page,Focus);
        });
    }
    Add(TEXT("Back"),[this]{ Back(); });
#endif
}
