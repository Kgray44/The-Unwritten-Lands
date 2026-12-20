#include "WayfinderMenu.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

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
        const TCHAR* Help=nullptr;
    };
    static const TCHAR* Groups[] = {TEXT("Waves & spray"),TEXT("Wind front"),TEXT("Light & transitions"),
        TEXT("Air & sound"),TEXT("Menu appearance"),TEXT("Streams & rain")};
    static const FKnob Knobs[] = {
        {0,TEXT("Swell gain"),&AIsland::SwellGain,0,2,.05f,TEXT("")},
        {0,TEXT("Choppiness"),&AIsland::Choppiness,0,1,.05f,TEXT("")},
        {0,TEXT("Spray density"),&AIsland::SprayDensity,0,2,.1f,TEXT("")},
        {0,TEXT("Spray onset"),&AIsland::SprayOnset,2,18,.5f,TEXT(" m/s")},
        {0,TEXT("Daytime reflections"),&AIsland::SunGlintScale,0,1,.05f,TEXT(" ×")},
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
        {2,TEXT("Wind adjustment"),&AIsland::WindAdjustmentSeconds,.25f,30,.25f,TEXT(" s")},
        {3,TEXT("Ambient sound gain"),&AIsland::Ambience,0,1,.02f,TEXT("")},
        {5,TEXT("Creek mouth spray"),&AIsland::MouthSpray,0,1,.05f,TEXT("%"),
            TEXT("Set how often spray bursts appear where the creek reaches the sea.")},
        {5,TEXT("Boulder spray"),&AIsland::BoulderSpray,0,1,.05f,TEXT("%"),
            TEXT("Adjust the spray where moving water meets rocks. Spray density also affects these bursts.")},
        {5,TEXT("Stream foam"),&AIsland::StreamFoam,0,1,.05f,TEXT("%"),
            TEXT("Set the density of flecks carried by the current. Zero hides this layer.")},
        {5,TEXT("Wading trail opacity"),&AIsland::BootTrailOpacity,0,1,.05f,TEXT("%"),
            TEXT("Adjust the bubbles behind each leg while wading. The leading bubble stays visible.")},
        {5,TEXT("Rain on water"),&AIsland::RainImpactRate,0,120,4,TEXT(" / s"),
            TEXT("Water impacts per second in full rain. Change the weather itself under Weather controls.")}
    };
    if (TuningGroup < 0)
    {
        Detail = TEXT("Adjust this solo session. Each section can restore the values it started with. Nothing is written to your world.");
        for (int32 I=0; I<UE_ARRAY_COUNT(Groups); ++I)
            Add(Groups[I],[this,I]{ TuningGroup=I; Show(Page); });
        Rows.Last().Hint=TEXT("Tune spray, foam, wading trails and raindrops on water for this visit.");
    }
    else
    {
        Title = Groups[TuningGroup];
        Detail = TuningGroup==0 ? TEXT("Resume to see the ocean respond. Weather profiles control their own swell.")
            : TuningGroup==1 ? TEXT("For ordinary wind fronts. Profiles have their own wind. Weather resumes when you return.")
            : TuningGroup==3 ? TEXT("The base wind sets strength and travel direction before storm effects. Sound gain affects the live world mix.")
            : TuningGroup==4 ? TEXT("Preview a palette on this local HUD. Reduced motion takes priority over the opening fade.")
            : TuningGroup==5 ? TEXT("Solo visual settings. Resume play to see the effects on water.")
            : TEXT("Transition times affect the next change. Evening controls apply outside weather profiles.");
        auto Allowed = [this](AIsland* Current){
            return Current && Current->Ready && Current->GetNetMode()==NM_Standalone && Current->HasAuthority() &&
                Session->PC.IsValid() && Session->PC->IsLocalController() && Session->PC->HasAuthority();
        };
        if (TuningGroup == 3)
        {
            if (!Session->OriginalWind.IsSet()) Session->OriginalWind = World->WindVelocity;
            const FVector2D Wind = World->WindVelocity;
            const double Bearing = FRotator::ClampAxis(FMath::RadiansToDegrees(FMath::Atan2(Wind.Y,Wind.X)));
            Choice(TEXT("Base wind"), [this,Allowed](int32 D){
                AIsland* Island = Session->Island();
                if (!Allowed(Island)) return;
                const auto V = Island->WindVelocity;
                const FVector2D Axis = V.IsNearlyZero() ? FVector2D(1.,0.) : V.GetSafeNormal();
                Island->ApplyLocalWindEdit([&]{ Island->WindVelocity = Axis * FMath::Clamp(V.Size() + .5*D, .5, 10.); });
                Show(Page, Focus);
            },FString::Printf(TEXT("%.1f m/s"),Wind.Size()));
            if (!Wind.IsNearlyZero())
                Choice(TEXT("Wind toward"), [this,Allowed](int32 D){
                    AIsland* Island = Session->Island();
                    if (!Allowed(Island)) return;
                    Island->ApplyLocalWindEdit([&]{ Island->WindVelocity = Island->WindVelocity.GetRotated(D*5.); });
                    Show(Page, Focus);
                },FString::Printf(TEXT("%03d°"),FMath::RoundToInt32(Bearing)%360));
        }
        if (TuningGroup == 4)
        {
            auto* HUD = Session->HUD.Get();
            if (Session->Preferences->Options.HighContrast)
                Detail=TEXT("High contrast overrides Slate and Paper. Brass stays visible. Reduced motion skips the opening fade.");
            if (!Session->OriginalInk.IsSet())
                Session->OriginalInk = FWayfinderSession::FInk{HUD->SlateSea,HUD->Paper,HUD->Brass,HUD->RevealSeconds};
            auto Color = [this,Allowed,HUD](FString Name, FLinearColor AWayfinderHUD::*Member,
                FLinearColor Initial, FColor B, FColor C, FColor D){
                const TArray<FLinearColor> Palette = {Initial,FLinearColor::FromSRGBColor(B),
                    FLinearColor::FromSRGBColor(C),FLinearColor::FromSRGBColor(D)};
                Choice(Name, [this,Allowed,Palette,Member](int32 Sign){
                    auto* Current = Session->HUD.Get();
                    if (!Current || !Allowed(Session->Island())) return;
                    Current->*Member = Cycle(Palette, Current->*Member, Sign);
                    Show(Page, Focus);
                },TEXT("#")+(HUD->*Member).ToFColorSRGB().ToHex().Left(6));
            };
            const auto& Original = Session->OriginalInk.GetValue();
            Color(TEXT("Slate"), &AWayfinderHUD::SlateSea, Original.Sea, FColor(10,26,51),FColor(17,38,34),FColor(17,18,23));
            Color(TEXT("Paper"), &AWayfinderHUD::Paper, Original.Paper,FColor::White,FColor(215,242,248),FColor(238,230,219));
            Color(TEXT("Brass"), &AWayfinderHUD::Brass, Original.Brass,FColor(129,224,213),FColor(246,177,144),FColor(255,231,167));
            Choice(TEXT("Opening fade"), [this,Allowed](int32 D){
                auto* Current = Session->HUD.Get();
                if (!Current || !Allowed(Session->Island())) return;
                Current->RevealSeconds = FMath::Clamp(Current->RevealSeconds+.02f*D,0.f,.4f);
                Show(Page, Focus);
            }, FString::Printf(TEXT("%.2f s"),HUD->RevealSeconds));
        }
        for (const auto& K : Knobs)
        {
            if (K.Group!=TuningGroup) continue;
            if (K.Member == &AIsland::SunGlintScale)
            {
                float Base = 0.f;
                if (!World->OceanMaterial || !World->OceanMaterial->GetScalarParameterValue(
                    FHashedMaterialParameterInfo(TEXT("WaterSpecular")),Base) || Base <= 0.f) continue;
            }
            const float Value = World->*K.Member;
            Session->TuningDefaults.FindOrAdd(K.Name,Value);
            const FString Display = K.Unit[0]==TCHAR('%') ? FString::Printf(TEXT("%d%%"),FMath::RoundToInt(Value*100.f)) :
                FString::SanitizeFloat(FMath::RoundToFloat(Value*100.f)/100.f) + K.Unit;
            Choice(K.Name,[this,Allowed,K](int32 D){
                AIsland* Island = Session->Island();
                if (!Allowed(Island)) return;
                float& Current = Island->*K.Member;
                auto Adjust=[&]{ Current = FMath::Clamp(Current + D*K.Step,K.Low,K.High); };
                if (K.Member==&AIsland::CloudDrift || K.Member==&AIsland::WindMultiplier || K.Member==&AIsland::WindRiseSeconds)
                    Island->ApplyLocalWindEdit(Adjust);
                else Adjust();
                Show(Page,Focus);
            },Display);
            if (K.Help) Rows.Last().Hint=K.Help;
        }
        Add(TEXT("Restore section"), [this,Allowed]{
            AIsland* Island = Session->Island();
            if (!Allowed(Island)) return;
            if (TuningGroup==4 && Session->OriginalInk.IsSet() && Session->HUD.IsValid())
            {
                auto* HUD = Session->HUD.Get();
                const auto& Original = Session->OriginalInk.GetValue();
                HUD->SlateSea = Original.Sea;
                HUD->Paper = Original.Paper;
                HUD->Brass = Original.Brass;
                HUD->RevealSeconds = Original.Fade;
            }
            auto Restore=[&]{
                if (TuningGroup==3 && Session->OriginalWind.IsSet()) Island->WindVelocity = Session->OriginalWind.GetValue();
                for (const auto& K : Knobs)
                    if (K.Group==TuningGroup)
                        if (const float* Original = Session->TuningDefaults.Find(K.Name)) Island->*K.Member = *Original;
            };
            if (TuningGroup==1 || TuningGroup==3) Island->ApplyLocalWindEdit(Restore);
            else Restore();
            Show(Page,Focus);
        });
    }
    Add(TEXT("Back"),[this]{ Back(); });
#endif
}
