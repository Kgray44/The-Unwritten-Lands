#include "WayfinderMenu.h"
#include "../RunningBuild.h"
#include "AudioDevice.h"
#include "Sound/SoundWave.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"

void SWayfinderMenu::SavedSettings()
{
    Applied = Title + TEXT(" applied on this device.");
    GazePage=0;
    Back();
}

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
            GazePage=0;
            Draft = Session->Preferences->Options;
            SaveError.Reset();
            Show(Next);
        };
        const int32 Volume = Session->Preferences->Options.Master;
        Add(TEXT("Audio"), [Open]{ Open(EFieldPage::Audio); }, Volume < 0 ? TEXT("Game mix") : FString::Printf(TEXT("%d%%"),Volume));
        if (Game) Rows.Last().Hint=Session->PC->GetWorld()->GetAudioDevice()
            ? TEXT("Adjust wind, rain and footsteps. Surf and streams share one volume control.")
            : TEXT("No audio device is available for this session.");
        if (Device)
        {
            Add(TEXT("Graphics"), [this]{
                SaveError.Reset();
                VideoDraft=FieldVideo::Quality();
                OriginalLevels = Levels = Scalability::GetQualityLevels();
                QualityPage = 0;
                Show(EFieldPage::Graphics);
            }, FieldVideo::SavedStatus());
            Rows.Last().Hint=TEXT("Choose internal resolution, shadows and detail. Scene presets keep your render scale and textures.");
            const float Cap=GEngine->GetGameUserSettings()->GetFrameRateLimit();
            Add(TEXT("Display"), [this]{ ReadVideo(); Show(EFieldPage::Display); },
                Cap>0.f ? FString::Printf(TEXT("%.0f fps cap"),Cap) : FString(TEXT("No frame cap")));
            Rows.Last().Hint=TEXT("Choose a window mode, resolution and frame limit. Screen changes revert after 15 seconds unless confirmed.");
        }
        else
        {
            Add(TEXT("Graphics"), nullptr, TEXT("Standalone"));
            Add(TEXT("Display"), nullptr, TEXT("Standalone"));
        }
        Add(TEXT("Camera"), [Open]{ Open(EFieldPage::Camera); },
            Session->PC->LocalWalkState().bFirstPerson ? TEXT("First person") : TEXT("Third person"));
        Rows.Last().Hint=FWayfinderOptions::GazeTrial()
            ? TEXT("Adjust perspective, walking motion, breathing and the way your camera follows you.")
            : TEXT("Choose a perspective and adjust the field of view, distance, blur and exposure.");
        Add(TEXT("Look sensitivity"), [Open]{ Open(EFieldPage::Look); }, TEXT("Mouse & controller"));
        Rows.Last().Hint=TEXT("Set mouse and right stick speed independently, invert either axis or filter small stick movements.");
        Add(TEXT("Keybinds"), [this]{ BindingGroup.Reset(); BindingNote.Reset(); Show(EFieldPage::Controls); },
            FString::Printf(TEXT("%d actions"),AHorizonController::Bindings().Num()));
        Rows.Last().Hint=TEXT("Reassign keyboard and mouse controls. F10 and controller Menu always reopen the field book.");
        Add(TEXT("Glider"),[this]{GliderSmoothingDraft=Session->Preferences->GliderSmoothing;SaveError.Reset();Show(EFieldPage::Glider);},TEXT("Flight handling"));
        Rows.Last().Hint=TEXT("Choose keyboard or mouse steering, auto-centering, and steering smoothing.");
        Add(TEXT("Interface"), [Open]{ Open(EFieldPage::Interface); }, TEXT("Accessibility"));
        Rows.Last().Hint=TEXT("Adjust text size, contrast, motion and how much you see while exploring.");
#if !UE_BUILD_SHIPPING
        Add(TEXT("Developer"), [this]{ Show(EFieldPage::Developer); }, Genesis::RunningBuild::Title);
        Rows.Last().Hint=FString::Printf(TEXT("%s. Inspect live values and performance. The host can change weather and water limits."), Genesis::RunningBuild::Title);
#endif
        Add(TEXT("Back"), [this]{ Back(); });
        QuickSettings();
        if (!Applied.IsEmpty())
        {
            if (Applied==TEXT("Quick settings saved.")) Rows[Rows.Num()-2].Hint=Applied;
            else if (Rows.IsValidIndex(Category)) Rows[Category].Hint=MoveTemp(Applied);
            Applied.Reset();
        }
        return;
    }
    if(Page==EFieldPage::Glider)
    {
        Title=TEXT("Glider");Kicker=TEXT("PERSONAL     /     FLIGHT");
        Detail=SaveError.IsEmpty()?TEXT("Choose how the glider responds to you. Steering and centering save immediately; Apply saves the smoothing slider."):SaveError;
        auto* Pref=Session->Preferences.Get();
        Add(TEXT("Steering"),[this]{
            auto* P=Session->Preferences.Get();
            SaveError=P&&P->SetGliderMouseSteering(!P->GliderMouseSteering)?FString():FString(TEXT("Could not save steering; previous choice preserved."));
            Show(Page,Focus);
        },Pref->GliderMouseSteering?TEXT("Mouse"):TEXT("Keyboard (WASD)"));
        Rows.Last().Hint=TEXT("Mouse follows your view in flight, WASD does nothing in the air. Default keyboard.");
        Add(TEXT("Auto-centering"),[this]{
            auto* P=Session->Preferences.Get();
            SaveError=P&&P->SetGliderHandling(!P->GliderAutoCenter,P->GliderSmoothing)?FString():FString(TEXT("Could not save centering; previous choice preserved."));
            Show(Page,Focus);
        },Pref->GliderAutoCenter?TEXT("On"):TEXT("Off"));
        Rows.Last().Hint=TEXT("Keyboard only: off holds the bank and pitch where you release the key. On returns to neutral trim.");
        Add(TEXT("Variometer"),[this]{
            auto* P=Session->Preferences.Get();
            SaveError=P&&P->ToggleGliderVario()?FString():FString(TEXT("Could not save variometer preference; previous choice preserved."));
            Show(Page,Focus);
        },Pref->ShowGliderVario?TEXT("On"):TEXT("Off"));
        Rows.Last().Hint=TEXT("Optional climb, total-energy estimate and modeled rising-air readout; never required to fly.");
        Choice(TEXT("Variometer audio"),[this](int32 Direction){
            auto* P=Session->Preferences.Get();const int32 Strength=FMath::Clamp(P->GliderVarioAudio+10*(Direction<0?-1:1),0,100);
            SaveError=P->SetGliderVarioAudio(Strength)?FString():FString(TEXT("Could not save tone volume."));Show(Page,Focus);
        },Pref->GliderVarioAudio?FString::Printf(TEXT("%d%%"),Pref->GliderVarioAudio):FString(TEXT("Off")));
        Rows.Last().Hint=TEXT("Optional quiet rising and sinking tones: strength 0 disables, saved immediately.");
        Percent(TEXT("Steering smoothing"),GliderSmoothingDraft);
        Rows.Last().Hint=TEXT("0% direct input, 100% very gradual. Mechanical and aerodynamic rate limits always apply.");
        Add(TEXT("Apply"),[this]{
            auto* P=Session->Preferences.Get();
            SaveError=P&&P->SetGliderHandling(P->GliderAutoCenter,GliderSmoothingDraft)?FString(TEXT("Glider handling saved on this device.")):FString(TEXT("Could not save smoothing; previous choice preserved."));
            Show(Page,Focus);
        });
        Add(TEXT("Reset smoothing"),[this]{GliderSmoothingDraft=65;SaveError.Reset();Show(Page,Focus);},TEXT("65% default"));
        Add(TEXT("Back"),[this]{LeaveSettings([this]{Back();});});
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
        auto Channel=[this](FString Label,int32& Value){ Percent(MoveTemp(Label),Value); };
        Channel(TEXT("Master volume"), Draft.Master);
        if (auto* Island = Session->Island())
        {
            if (Cast<USoundWave>(Island->Boughs)) Channel(TEXT("Wind"), Draft.Wind);
            if (Cast<USoundWave>(Island->Swash) || Cast<USoundWave>(Island->Runnel) ||
                Cast<USoundWave>(Island->Riffle)) Channel(TEXT("Surf & streams"), Draft.Surf);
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
        Percent(TEXT("Mouse"), Draft.Mouse,25,200);
        Add(TEXT("Invert mouse Y"), [this]{ Draft.InvertMouse = !Draft.InvertMouse; Show(Page,Focus); },
            Draft.InvertMouse ? TEXT("On") : TEXT("Off"));
        Percent(TEXT("Right stick"), Draft.Stick,25,200);
        Add(TEXT("Invert stick Y"), [this]{ Draft.InvertStick = !Draft.InvertStick; Show(Page,Focus); },
            Draft.InvertStick ? TEXT("On") : TEXT("Off"));
        Percent(TEXT("Extra dead zone"),Draft.DeadZone,0,40);
        Add(TEXT("Reset look"), [this]{
            Draft.Mouse = Draft.Stick = 100;
            Draft.InvertMouse = Draft.InvertStick = false;
            Draft.DeadZone = 0;
            Show(Page,Focus);
        });
    }
    else if (GazePage==3 && FWayfinderOptions::GazeTrial())
    {
        Title=TEXT("Camera response");
        Detail=TEXT("Collision recovery controls the return to open space. The camera moves inward immediately.");
        Choice(TEXT("Horizontal follow"), [this](int32 D){
            Draft.Gaze.Response=Cycle<int32>({0,1,2},Draft.Gaze.Response,D);
            Show(Page,Focus);
        },Draft.Gaze.Response==0 ? TEXT("Immediate") : Draft.Gaze.Response==1 ? TEXT("Natural") : TEXT("Soft"));
        Choice(TEXT("Vertical follow"), [this](int32 D){
            Draft.Gaze.Vertical=Cycle<int32>({0,1,2},Draft.Gaze.Vertical,D);
            Show(Page,Focus);
        },Draft.Gaze.Vertical==0 ? TEXT("Immediate") : Draft.Gaze.Vertical==1 ? TEXT("Natural") : TEXT("Soft"));
        Choice(TEXT("Collision recovery"), [this](int32 D){
            Draft.Gaze.Recovery=Cycle<int32>({0,1,2},Draft.Gaze.Recovery,D);
            Show(Page,Focus);
        },Draft.Gaze.Recovery==0 ? TEXT("Immediate") : Draft.Gaze.Recovery==1 ? TEXT("Natural") : TEXT("Soft"));
        Choice(TEXT("Free look return"), [this](int32 D){
            Draft.Gaze.Recenter=Cycle<int32>({0,1,2},Draft.Gaze.Recenter,D);
            Show(Page,Focus);
        },Draft.Gaze.Recenter==0 ? TEXT("Immediate") : Draft.Gaze.Recenter==1 ? TEXT("Natural") : TEXT("Soft"));
        Add(TEXT("Camera movement"),[this]{ Back(); });
        Add(TEXT("Reset response"),[this]{
            Draft.Gaze.Response=Draft.Gaze.Vertical=Draft.Gaze.Recovery=Draft.Gaze.Recenter=1;
            Show(Page,Focus);
        });
    }
    else if (GazePage==4 && FWayfinderOptions::GazeTrial())
    {
        Title=TEXT("Stride and balance");
        Detail=TEXT("Running includes sprinting. Set head pitch to 0% to keep the horizon steady.");
        const auto Motion=[this](const TCHAR* Label, int FreeGaze::FCameraOptions::*Field)
        {
            Choice(Label,[this,Field](int32 D){
                auto& Value=Draft.Gaze.*Field;
                Value=Cycle<int32>({0,25,50,75,100},Value,D);
                Show(Page,Focus);
            },FString::Printf(TEXT("%d%%"),Draft.Gaze.*Field));
        };
        Motion(TEXT("Running motion"),&FreeGaze::FCameraOptions::RunPercent);
        Motion(TEXT("Side sway"),&FreeGaze::FCameraOptions::SwayPercent);
        Motion(TEXT("Acceleration and braking"),&FreeGaze::FCameraOptions::AccelPercent);
        Motion(TEXT("Head pitch"),&FreeGaze::FCameraOptions::RotationPercent);
        Add(TEXT("Back to First person"),[this]{ Back(); });
        Add(TEXT("Reset stride and balance"),[this]{
            const FreeGaze::FCameraOptions Defaults;
            Draft.Gaze.RunPercent=Defaults.RunPercent;
            Draft.Gaze.SwayPercent=Defaults.SwayPercent;
            Draft.Gaze.AccelPercent=Defaults.AccelPercent;
            Draft.Gaze.RotationPercent=Defaults.RotationPercent;
            Show(Page,Focus);
        });
    }
    else if (GazePage==2 && FWayfinderOptions::GazeTrial())
    {
        Title=TEXT("First person");
        Detail=TEXT("Adjust walking, breathing and landing here. Stride and balance controls running and sway.");
        Choice(TEXT("Field of view"), [this](int32 D){
            Draft.Gaze.EyeDegrees=Cycle<int32>({0,65,70,75,80,85,90,95,100,105,110},Draft.Gaze.EyeDegrees,D);
            Show(Page,Focus);
        },Draft.Gaze.EyeDegrees ? FString::Printf(TEXT("%dÂ°"),Draft.Gaze.EyeDegrees) : TEXT("Match third person"));
        Choice(TEXT("Walking motion"), [this](int32 D){
            Draft.Gaze.BobPercent=Cycle<int32>({0,25,50,75,100},Draft.Gaze.BobPercent,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d%%"),Draft.Gaze.BobPercent));
        Choice(TEXT("Breathing"), [this](int32 D){
            Draft.Gaze.BreathPercent=Cycle<int32>({0,25,50,75,100},Draft.Gaze.BreathPercent,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d%%"),Draft.Gaze.BreathPercent));
        Choice(TEXT("Landing motion"), [this](int32 D){
            Draft.Gaze.LandingPercent=Cycle<int32>({0,25,50,75,100},Draft.Gaze.LandingPercent,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d%%"),Draft.Gaze.LandingPercent));
        Add(TEXT("Stride and balance"),[this]{ ResponseRow=Focus; GazePage=4; Show(Page,0); });
        Add(TEXT("Back to Camera"),[this]{ Back(); });
        Add(TEXT("Reset first person"),[this]{
            const FreeGaze::FCameraOptions DefaultEye;
            Draft.Gaze.EyeDegrees=DefaultEye.EyeDegrees;
            Draft.Gaze.BobPercent=DefaultEye.BobPercent;
            Draft.Gaze.BreathPercent=DefaultEye.BreathPercent;
            Draft.Gaze.LandingPercent=DefaultEye.LandingPercent;
            Draft.Gaze.RunPercent=DefaultEye.RunPercent;
            Draft.Gaze.SwayPercent=DefaultEye.SwayPercent;
            Draft.Gaze.AccelPercent=DefaultEye.AccelPercent;
            Draft.Gaze.RotationPercent=DefaultEye.RotationPercent;
            Show(Page,Focus);
        });
    }
    else if (GazePage==1 && FWayfinderOptions::GazeTrial())
    {
        Title=TEXT("Camera movement");
        Detail=TEXT("Reduced motion overrides smoothing, head movement and sprint effects.");
        Choice(TEXT("Shoulder"), [this](int32 D){
            Draft.Gaze.Shoulder=Cycle<int32>({-44,-22,0,22,44},Draft.Gaze.Shoulder,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%+d cm"),Draft.Gaze.Shoulder));
        Choice(TEXT("View transition"), [this](int32 D){
            Draft.Gaze.BlendMs=Cycle<int32>({0,200,300,400,500,750},Draft.Gaze.BlendMs,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d ms"),Draft.Gaze.BlendMs));
        Add(TEXT("Camera response"),[this]{ ResponseRow=Focus; GazePage=3; Show(Page,0); });
        Choice(TEXT("Pivot height"), [this](int32 D){
            Draft.Gaze.PivotCm=Cycle<int32>({0,15,25,38,48,55,65},Draft.Gaze.PivotCm,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d cm"),Draft.Gaze.PivotCm));
        Choice(TEXT("Sprint field of view"), [this](int32 D){
            Draft.Gaze.SprintFov=Cycle<int32>({0,1,2,3,4},Draft.Gaze.SprintFov,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("+%dÂ°"),Draft.Gaze.SprintFov));
        Choice(TEXT("Look ahead"), [this](int32 D){
            Draft.Gaze.AnticipationCm=Cycle<int32>({0,10,20,30,45,60},Draft.Gaze.AnticipationCm,D);
            Show(Page,Focus);
        },FString::Printf(TEXT("%d cm"),Draft.Gaze.AnticipationCm));
        Add(TEXT("Back to Camera"),[this]{ Back(); });
        Add(TEXT("Reset movement"),[this]{
            Draft.Gaze.Shoulder=22; Draft.Gaze.BlendMs=400;
            Draft.Gaze.PivotCm=38; Draft.Gaze.SprintFov=Draft.Gaze.AnticipationCm=0;
            Show(Page,Focus);
        });
    }
    else
    {
        Title = TEXT("Camera");
        Detail = FString::Printf(TEXT("Follow distance shortens the third-person view. Hold %s to inspect."),*Session->PC->KeyLabel(EKeys::RightMouseButton));
        Add(TEXT("Switch perspective"), [this]{
            Session->PC->ToggleView();
            // Keep a dirty draft open so a perspective change cannot silently discard it.
            if (HasChanges())
                Show(Page,Focus);
            else
                Session->HUD->CloseFieldMenu();
        }, Session->PC->LocalWalkState().bFirstPerson ? TEXT("First person") : TEXT("Third person"));
        FieldOfView();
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
        if (FWayfinderOptions::GazeTrial())
        {
            Add(TEXT("Camera movement"),[this]{ CameraRow=Focus; GazePage=1; Show(Page,0); });
            Add(TEXT("First person"),[this]{ CameraRow=Focus; GazePage=2; Show(Page,0); });
        }
        Add(TEXT("Reset camera"), [this]{
            Draft.Gaze={};
            Draft.FieldOfView=0; Draft.Distance=100; Draft.Blur=-1; Draft.DaylightTenths=FWayfinderOptions::DefaultDaylight;
            Show(Page,Focus);
        });
    }
    if (Session->Preferences->CanWrite)
        Add(TEXT("Apply"), [this]{
            if (Session->Preferences->Apply(Draft)) SavedSettings();
            else { SaveError = TEXT("Could not save preferences."); Show(Page,Focus); }
        });
    else Detail = TEXT("Unknown preferences file preserved. Defaults are active.");
    if (!SaveError.IsEmpty()) Detail = SaveError;
    Add(TEXT("Cancel"), [this]{ GazePage=0; Back(); });
}
