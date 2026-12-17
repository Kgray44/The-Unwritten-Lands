#include "WayfinderMenu.h"
#include "AudioDevice.h"
#include "Sound/SoundWave.h"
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
        const int32 Volume = Session->Preferences->Options.Master;
        Add(TEXT("Audio"), [Open]{ Open(EFieldPage::Audio); }, Volume < 0 ? TEXT("Game mix") : FString::Printf(TEXT("%d%%"),Volume));
        if (Device)
        {
            Add(TEXT("Graphics"), [this]{
                OriginalLevels = Levels = Scalability::GetQualityLevels();
                QualityPage = 0;
                Show(EFieldPage::Graphics);
            }, TEXT("Scene & detail"));
            Add(TEXT("Display"), [this]{ ReadVideo(); Show(EFieldPage::Display); }, TEXT("Screen & frame rate"));
        }
        else
        {
            Add(TEXT("Graphics"), nullptr, TEXT("Standalone"));
            Add(TEXT("Display"), nullptr, TEXT("Standalone"));
        }
        Add(TEXT("Camera"), [Open]{ Open(EFieldPage::Camera); },
            Session->PC->LocalWalkState().bFirstPerson ? TEXT("First person") : TEXT("Third person"));
        Add(TEXT("Look sensitivity"), [Open]{ Open(EFieldPage::Look); }, TEXT("Mouse & controller"));
        Add(TEXT("Keybinds"), [this]{ BindingGroup.Reset(); BindingNote.Reset(); Show(EFieldPage::Controls); },
            FString::Printf(TEXT("%d actions"),AHorizonController::Bindings().Num()));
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
        Detail = TEXT("Each level adjusts the local mix. The weather and your surroundings still shape what you hear.");
        if (!Game || !Session->PC->GetWorld()->GetAudioDevice())
        {
            Add(TEXT("Master volume"), nullptr, Game ? TEXT("No audio device") : TEXT("Standalone"));
            Add(TEXT("Back"), [this]{ Back(); });
            return;
        }
        auto Channel = [this](FString Name, int32& Value){
            Choice(Name, [this,&Value](int32 D){
                Value = FMath::Clamp((Value < 0 ? 100 : Value) + D*5,0,100);
                Show(Page, Focus);
            }, FString::Printf(TEXT("%d%%"), Value < 0 ? 100 : Value));
        };
        Channel(TEXT("Master volume"), Draft.Master);
        if (auto* Island = Session->Island())
        {
            if (Cast<USoundWave>(Island->Boughs)) Channel(TEXT("Wind"), Draft.Wind);
            if (Cast<USoundWave>(Island->Swash)) Channel(TEXT("Surf"), Draft.Surf);
            if (Cast<USoundWave>(Island->Showers)) Channel(TEXT("Rain"), Draft.Rain);
            if (Cast<USoundWave>(Island->Splash) || Island->Treads.ContainsByPredicate([](const auto& Sound){
                return Cast<USoundWave>(Sound.Get()) != nullptr;
            })) Channel(TEXT("Footsteps & splashes"), Draft.Steps);
        }
        Add(TEXT("Reset volume"), [this]{
            Draft.Master = Draft.Wind = Draft.Surf = Draft.Rain = Draft.Steps = 100;
            Show(Page,Focus);
        });
    }
    else if (Page == EFieldPage::Look)
    {
        Title = TEXT("Look sensitivity");
        Detail = TEXT("Applies to the walking camera. The extra dead zone filters small right-stick movements after input mapping.");
        auto Speed = [this](FString Label, int32& Value){
            Choice(Label, [this,&Value](int32 D){
                Value = FMath::Clamp(Value + D*5,25,200);
                Show(Page,Focus);
            }, FString::Printf(TEXT("%d%%"),Value));
        };
        Speed(TEXT("Mouse"), Draft.Mouse);
        Add(TEXT("Invert mouse Y"), [this]{ Draft.InvertMouse = !Draft.InvertMouse; Show(Page,Focus); },
            Draft.InvertMouse ? TEXT("On") : TEXT("Off"));
        Speed(TEXT("Right stick"), Draft.Stick);
        Add(TEXT("Invert stick Y"), [this]{ Draft.InvertStick = !Draft.InvertStick; Show(Page,Focus); },
            Draft.InvertStick ? TEXT("On") : TEXT("Off"));
        Choice(TEXT("Extra dead zone"), [this](int32 D){
            Draft.DeadZone = FMath::Clamp(Draft.DeadZone+D*5,0,40);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d%%"),Draft.DeadZone));
        Add(TEXT("Reset look"), [this]{
            Draft.Mouse = Draft.Stick = 100;
            Draft.InvertMouse = Draft.InvertStick = false;
            Draft.DeadZone = 0;
            Show(Page,Focus);
        });
    }
    else
    {
        Title = TEXT("Camera");
        Detail = FString::Printf(TEXT("Follow distance shortens the third-person view. Hold %s to inspect."),*Session->PC->KeyLabel(EKeys::RightMouseButton));
        Add(TEXT("Switch perspective"), [this]{
            Session->PC->ToggleView();
            Session->HUD->CloseFieldMenu();
        }, Session->PC->LocalWalkState().bFirstPerson ? TEXT("First person") : TEXT("Third person"));
        Choice(TEXT("Field of view"), [this](int32 D){
            Draft.FieldOfView = Cycle<int32>({0,65,70,75,80,85,90,95,100,105,110},Draft.FieldOfView,D);
            Show(Page,Focus);
        }, Draft.FieldOfView ? FString::Printf(TEXT("%d°"),Draft.FieldOfView) : TEXT("Game default"));
        Choice(TEXT("Follow distance"), [this](int32 D){
            Draft.Distance = Cycle<int32>({65,70,75,80,85,90,95,100},Draft.Distance,D);
            Show(Page,Focus);
        }, FString::Printf(TEXT("%d%%"),Draft.Distance));
        Choice(TEXT("Motion blur"), [this](int32 D){
            Draft.Blur = Cycle<int32>({-1,0,10,20,30,40,50,60,70,80,90,100},Draft.Blur,D);
            Show(Page,Focus);
        }, Draft.Blur < 0 ? TEXT("Game default") : FString::Printf(TEXT("%d%%"),Draft.Blur));
        Choice(TEXT("Daylight exposure"), [this](int32 D){
            Draft.DaylightTenths = FMath::Clamp(Draft.DaylightTenths+D,-12,4);
            Show(Page,Focus);
        }, FString::Printf(TEXT("%+.1f EV"), Draft.DaylightTenths*.1f));
        Add(TEXT("Reset camera"), [this]{
            Draft.FieldOfView=0; Draft.Distance=100; Draft.Blur=-1; Draft.DaylightTenths=FWayfinderOptions::DefaultDaylight;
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
