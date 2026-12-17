#include "WayfinderMenu.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"

void SWayfinderMenu::OptionsPage()
{
    const bool Game = Session->PC->GetWorld()->WorldType == EWorldType::Game;
    const bool Device = Game && GEngine && GEngine->GetGameUserSettings();
    Kicker = TEXT("PERSONAL     /     SETTINGS");
    if (Page == EFieldPage::Settings)
    {
        Title = TEXT("Settings");
        Detail = Game ? TEXT("Your preferences stay on this device. Weather controls are separate.")
                      : TEXT("Editor windows share rendering and audio. Change device options in standalone play.");
        auto Open = [this](EFieldPage Next){
            Draft = Session->Preferences->Options;
            SaveError.Reset();
            Show(Next);
        };
        Add(TEXT("Audio"), [Open]{ Open(EFieldPage::Audio); });
        if (Device)
        {
            Add(TEXT("Graphics"), [this]{
                OriginalLevels = Levels = Scalability::GetQualityLevels();
                QualityPage = 0;
                Show(EFieldPage::Graphics);
            });
            Add(TEXT("Display"), [this]{ ReadVideo(); Show(EFieldPage::Display); });
        }
        else
        {
            Add(TEXT("Graphics"), nullptr, TEXT("Standalone"));
            Add(TEXT("Display"), nullptr, TEXT("Standalone"));
        }
        Add(TEXT("Camera"), [Open]{ Open(EFieldPage::Camera); });
        Add(TEXT("Keybinds"), [this]{ BindingGroup.Reset(); BindingNote.Reset(); Show(EFieldPage::Controls); });
        Add(TEXT("Interface"), [Open]{ Open(EFieldPage::Interface); }, TEXT("Accessibility"));
#if !UE_BUILD_SHIPPING
        Add(TEXT("Developer"), [this]{ Show(EFieldPage::Developer); }, TEXT("Temporary"));
#endif
        Add(TEXT("Back"), [this]{ Back(); });
        return;
    }
    if (Page == EFieldPage::Controls)
    {
        Keybinds();
        return;
    }
    if (Page == EFieldPage::Audio)
    {
        Title = TEXT("Audio");
        Detail = TEXT("Master volume affects this game only. Wind, surf, showers and footsteps share the coastal mix.");
        if (!Game || !Session->PC->GetWorld()->GetAudioDevice())
        {
            Add(TEXT("Master volume"), nullptr, Game ? TEXT("No audio device") : TEXT("Standalone"));
            Add(TEXT("Back"), [this]{ Back(); });
            return;
        }
        Add(TEXT("Master volume"), [this]{
            Draft.Master = Draft.Master < 0 ? 90 : Draft.Master <= 0 ? 100 : FMath::Max(0,Draft.Master-10);
            Show(Page,Focus);
        }, Draft.Master < 0 ? TEXT("Game default") : FString::Printf(TEXT("%d%%"), Draft.Master));
        Add(TEXT("Reset volume"), [this]{ Draft.Master = 100; Show(Page,Focus); });
    }
    else
    {
        Title = TEXT("Camera");
        Detail = FString::Printf(TEXT("Lens and blur apply to normal play. Hold %s to inspect."),*Session->PC->KeyLabel(EKeys::RightMouseButton));
        Add(TEXT("Switch perspective"), [this]{
            Session->PC->ToggleView();
            Session->HUD->CloseFieldMenu();
        }, Session->PC->LocalWalkState().bFirstPerson ? TEXT("First person") : TEXT("Third person"));
        Add(TEXT("Field of view"), [this]{
            Draft.FieldOfView = Draft.FieldOfView >= 110 ? 0 : Draft.FieldOfView ? Draft.FieldOfView+5 : 65;
            Show(Page,Focus);
        }, Draft.FieldOfView ? FString::Printf(TEXT("%d°"),Draft.FieldOfView) : TEXT("Game default"));
        Add(TEXT("Motion blur"), [this]{
            Draft.Blur = Draft.Blur < 0 ? 0 : Draft.Blur >= 100 ? -1 : Draft.Blur+10;
            Show(Page,Focus);
        }, Draft.Blur < 0 ? TEXT("Game default") : FString::Printf(TEXT("%d%%"),Draft.Blur));
        Add(TEXT("Daylight exposure"), [this]{
            Draft.DaylightTenths = Draft.DaylightTenths >= 4 ? -12 : Draft.DaylightTenths+1;
            Show(Page,Focus);
        }, FString::Printf(TEXT("%+.1f EV"), Draft.DaylightTenths*.1f));
        Add(TEXT("Reset camera"), [this]{
            Draft.FieldOfView=0; Draft.Blur=-1; Draft.DaylightTenths=FWayfinderOptions::DefaultDaylight;
            Show(Page,Focus);
        });
    }
    if (Session->Preferences->CanWrite)
        Add(TEXT("Apply"), [this]{
            if (Session->Preferences->Apply(Draft)) Back();
            else { SaveError = TEXT("Could not save preferences."); Show(Page,Focus); }
        });
    else Detail = TEXT("Unknown preferences file preserved. Defaults are active.");
    if (!SaveError.IsEmpty()) Detail = SaveError;
    Add(TEXT("Cancel"), [this]{ Back(); });
}
