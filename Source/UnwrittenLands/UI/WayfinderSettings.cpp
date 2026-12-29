#include "WayfinderMenu.h"
#include "../Aether/Riverbank.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "GameFramework/GameUserSettings.h"

void SWayfinderMenu::Percent(FString Label, int32& Value, int32 Min, int32 Max)
{
    Choice(MoveTemp(Label), [this,&Value,Min,Max](int32 D){
        Value=FMath::Clamp((Value<0 ? 100 : Value)+D*5,Min,Max);
        Show(Page,Focus);
    }, FString::Printf(TEXT("%d%%"),Value<0 ? 100 : Value));
    Rows.Last().Percent=&Value;
    Rows.Last().MinPercent=Min;
    Rows.Last().MaxPercent=Max;
}

void SWayfinderMenu::FieldOfView()
{
    Choice(TEXT("Field of view"), [this](int32 D){
        Draft.FieldOfView=Cycle<int32>({0,65,70,75,80,85,90,95,100,105,110},Draft.FieldOfView,D);
        Show(Page,Focus);
    },Draft.FieldOfView ? FString::Printf(TEXT("%d°"),Draft.FieldOfView) : TEXT("90° (default)"));
}

void SWayfinderMenu::Accessibility()
{
    Choice(TEXT("Interface size"), [this](int32 D){
        Draft.Scale=Cycle<int32>({100,115,130},Draft.Scale,D);
        Show(Page,Focus);
    },FString::Printf(TEXT("%d%%"),Draft.Scale));
    Add(TEXT("High contrast"), [this]{ Draft.HighContrast=!Draft.HighContrast; Show(Page,Focus); },
        Draft.HighContrast ? TEXT("On") : TEXT("Off"));
    Add(TEXT("Reduce menu motion"), [this]{ Draft.ReducedMotion=!Draft.ReducedMotion; Show(Page,Focus); },
        Draft.ReducedMotion ? TEXT("On") : TEXT("Off"));
}

static FString GesturePath(const UWayfinderPreferences& Preferences)
{
    return IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(
        *(Preferences.Directory()/TEXT("GestureInput.txt")));
}

void FWayfinderSession::LoadGestureInput()
{
#if PLATFORM_WINDOWS
    if (!Preferences.IsValid()) return;
    GestureFile=GesturePath(*Preferences.Get());
    GestureInput=WayfinderII::ReadGestureInput(*GestureFile);
#endif
}

bool FWayfinderSession::ApplyGestureInput(bool Press)
{
#if PLATFORM_WINDOWS
    if (!Preferences.IsValid() || !HUD.IsValid() || GestureFile.IsEmpty() ||
        GestureFile!=GesturePath(*Preferences.Get()) || GestureInput==WayfinderII::EGestureInput::Protected)
        return false;
    if (Press==PressToOpen()) return true;
    if (!IFileManager::Get().MakeDirectory(*Preferences->Directory(),true)) return false;
    const auto Temp=GestureFile+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".part");
    if (!WayfinderII::SaveGestureInput(*GestureFile,*Temp,GestureInput,Press)) return false;
    HUD->CloseGestureWheel();
    GestureInput=Press ? WayfinderII::EGestureInput::Press : WayfinderII::EGestureInput::Hold;
    return true;
#else
    return false;
#endif
}

void SWayfinderMenu::GestureSettings()
{
    Kicker=TEXT("INTERFACE     /     ACCESSIBILITY");
    Title=TEXT("Gesture input");
    Detail=GestureError.IsEmpty() ? TEXT("Invitations always require a deliberate reply.") : GestureError;
    auto Option=[this](bool Press,const TCHAR* Label,const TCHAR* Hint){
        Add(Label,[this,Press]{
            PressDraft=Press;
            GestureError.Reset();
            Show(Page,Focus);
        },PressDraft==Press ? TEXT("Selected") : TEXT(""));
        Rows.Last().Hint=Hint;
    };
    Option(false,TEXT("Hold and release"),TEXT("Hold the gesture key and aim. Release in the centre to cancel."));
    Option(true,TEXT("Press and confirm"),TEXT("Press once to open. Aim or use arrows, then Enter, A or click. Esc or B cancels."));
    Add(TEXT("Apply"),[this]{
        if (Session->ApplyGestureInput(PressDraft)) Back();
        else
        {
            GestureError=TEXT("Could not save gesture input. Your previous setting is still active.");
            Show(Page,Focus);
        }
    });
    Rows.Last().Hint=GestureError.IsEmpty() ? TEXT("Save the selected gesture control for this player.") : GestureError;
    Add(TEXT("Cancel"),[this]{ Back(); });
    Rows.Last().Hint=TEXT("Leave without saving.");
}

void SWayfinderMenu::QuickSettings()
{
    // Retain the same delegates and guards on every subpage. The final
    // row on the overview is the return to the game menu.
    Sections=Rows;
    QuickApply=INDEX_NONE;
    for (int32 I=0; I<Sections.Num(); ++I)
        if (Rows[I].Execute) Rows[I].Execute=[this,I]{ SwitchSection(I); };
    if (!Session->Preferences->CanWrite)
    {
        Detail=TEXT("Preferences could not be read. The original file is protected.");
        Add(TEXT("Preferences are read-only"),nullptr);
        return;
    }
    if (Session->PC->GetWorld()->WorldType==EWorldType::Game && Session->PC->GetWorld()->GetAudioDevice())
    {
        Percent(TEXT("Master volume"),Draft.Master);
        Rows.Last().Hint=TEXT("Sets the whole mix. Open Audio to balance wind, water, rain and footsteps.");
    }
    FieldOfView();
    Rows.Last().Hint=TEXT("A wider view shows more of the world. Set a separate first-person view under Camera.");
    Percent(TEXT("Mouse sensitivity"),Draft.Mouse,25,200);
    Rows.Last().Hint=TEXT("Adjust how quickly you turn while exploring. Look sensitivity also has stick and inversion controls.");
    Percent(TEXT("Right stick"),Draft.Stick,25,200);
    Rows.Last().Hint=TEXT("Adjust how quickly you turn with a controller. Change the dead zone under Look sensitivity.");
    Accessibility();
    Rows[Rows.Num()-3].Hint=TEXT("Preview the size of menus and text. Apply to keep the new size.");
    Rows[Rows.Num()-2].Hint=TEXT("Use a dark background with brighter text for easier reading.");
    Rows.Last().Hint=FWayfinderOptions::GazeTrial()
        ? TEXT("Skip menu fades and steady the camera, including head movement and sprint effects.")
        : TEXT("Skip the fade when opening a menu.");
    if(!Session->FrontDoor&&Session->Solo()&&Session->IsReady()&&Session->Island()&&!Session->Island()->IsShowcase()){
        const bool Enabled=FirstLight::Active(*Session->Island());
        Add(TEXT("World rules · Aether"),[this]{
            auto* Land=Session->Island();
            auto* Walker=Session->PC.IsValid()?Session->PC->GetCharacter():nullptr;
            if(!Land||!Walker||!Session->Solo())return;
            Applied=FirstLight::Enable(*Land,*Walker);
            Category=Focus;
            Show(Page,Focus);
        },Enabled?FirstLight::Tune(*Session->Island(),TEXT("Profile")):FString(TEXT("Natural")));
        Rows.Last().Hint=Enabled?TEXT("Choose Natural to suspend light and wind. Save the change with a Waymark."):
            TEXT("Solo host. Choose Awakening beside your unlit lantern on a clear shore. Save with a Waymark.");
        if(Enabled){
            auto Rule=[this](FName Key,const TCHAR* Label,const TCHAR* Hint){
                const auto Current=FirstLight::Tune(*Session->Island(),Key);
                if(Current.IsEmpty())return;
                Choice(Label,[this,Key](int32 D){
                    if(auto* Land=Session->Island())Applied=FirstLight::Tune(*Land,Key,D);
                    Show(Page,Focus);
                },Current);
                Rows.Last().Hint=Hint;
            };
            Rule(TEXT("Profile"),TEXT("Aether profile"),TEXT("Solo owner. Changes apply at a safe boundary. Cycle to Awakening to reset. Existing bindings keep their edition."));
            Rule(TEXT("Peak"),TEXT("Maximum power"),TEXT("Custom · 1–60 W. New casts above the limit are refused."));
            Rule(TEXT("Sweep"),TEXT("Wind complexity"),TEXT("Custom · radius times seconds, up to 144. Lower values restrict larger patterns."));
            Rule(TEXT("Links"),TEXT("Linked pads"),TEXT("Custom · allow transfers between clear pads. Changing rules releases pending reservations."));
            Rule(TEXT("Alter"),TEXT("Material changes"),TEXT("Custom · allow new mill work. Finish any crossing and lower the load first."));
            Rule(TEXT("Weather"),TEXT("Local wind"),TEXT("Custom · allow or refuse new wind spells. Ordinary weather remains active."));
        }
    }
    QuickApply=Rows.Num();
    Add(TEXT("Apply"),[this]{
        if (!Session->Preferences->Apply(Draft)) SaveError=TEXT("Could not save preferences. Your changes are still here.");
        else { SaveError.Reset(); Applied=TEXT("Quick settings saved."); }
        Show(Page,Focus);
    });
    Rows.Last().Hint=SaveError.IsEmpty() ? TEXT("Save these changes on this device.") : SaveError;
    Add(TEXT("Cancel"),[this]{
        Draft=Session->Preferences->Options;
        SaveError.Reset();
        Show(Page,0);
    });
}

int32 SWayfinderMenu::SectionForPage() const
{
    switch (Page)
    {
    case EFieldPage::Audio: return 0;
    case EFieldPage::Graphics: return 1;
    case EFieldPage::Display: return 2;
    case EFieldPage::Camera: return 3;
    case EFieldPage::Look: return 4;
    case EFieldPage::Controls: return 5;
    case EFieldPage::Glider: return 6;
    case EFieldPage::GestureInput:
    case EFieldPage::Interface: return 7;
#if !UE_BUILD_SHIPPING
    case EFieldPage::Developer:
    case EFieldPage::Weather:
    case EFieldPage::Faces:
    case EFieldPage::Inspect:
    case EFieldPage::Tuning:
    case EFieldPage::Performance: return 8;
#endif
    default: return INDEX_NONE;
    }
}

bool SWayfinderMenu::InSettings() const
{
    return !Capturing.IsValid() && (Page==EFieldPage::Settings || Sections.IsValidIndex(SectionForPage()));
}

bool SWayfinderMenu::HasChanges() const
{
    switch (Page)
    {
    case EFieldPage::Audio:
    case EFieldPage::Camera:
    case EFieldPage::Look:
    case EFieldPage::Settings:
    case EFieldPage::Interface: return Draft.Encode()!=Session->Preferences->Options.Encode();
    case EFieldPage::GestureInput: return PressDraft!=Session->PressToOpen();
    case EFieldPage::Glider: return GliderSmoothingDraft!=Session->Preferences->GliderSmoothing;
    case EFieldPage::Graphics: return !(Levels==OriginalLevels) || VideoDraft!=FieldVideo::Quality();
    case EFieldPage::Display:
        if (auto* VideoSettings=GEngine ? GEngine->GetGameUserSettings() : nullptr)
            return OriginalHDR!=HDRDraft || CurrentSize!=PendingSize || CurrentMode!=PendingMode ||
                PendingSync!=VideoSettings->IsVSyncEnabled() || PendingCap!=VideoSettings->GetFrameRateLimit();
        return false;
    default: return false;
    }
}

void SWayfinderMenu::LeaveSettings(TFunction<void()> Leave)
{
    if (HasChanges())
    {
        Discarding=true;
        Ask(TEXT("Leave without applying your changes? Cancel to keep editing."),TEXT("Discard changes"),MoveTemp(Leave));
    }
    else Leave();
}

void SWayfinderMenu::SwitchSection(int32 Section)
{
    if (!InSettings()) return;
    const bool Overview=Section==INDEX_NONE;
    if (!Overview && (!Sections.IsValidIndex(Section) || !Sections[Section].Execute)) return;
    const bool Home=Section==Sections.Num()-1;
    LeaveSettings([this,Section,Overview,Home]{
        BindingGroup.Reset();
        BindingNote.Reset();
        GazePage=0;
        QualityPage=0;
        TuningGroup=-1;
        PerformanceReport=false;
        Draft=Session->Preferences->Options;
        SaveError.Reset();
        if (Home) { Show(EFieldPage::Home,HomeRow); return; }
        if (Overview) { Show(EFieldPage::Settings,Category); return; }
        Category=Section;
        auto OpenSection=Sections[Section].Execute;
        OpenSection();
    });
}

void SWayfinderMenu::MoveSection(int32 Direction)
{
    const int32 Count=Sections.Num()-1;
    int32 Index=SectionForPage();
    if (Index<0 && Direction<0) Index=Count;
    for (int32 N=0; N<=Count; ++N)
    {
        Index=(Index+Direction+Count+1)%(Count+1);
        if (Index==Count) { SwitchSection(INDEX_NONE); return; }
        if (Sections[Index].Execute) { SwitchSection(Index); return; }
    }
}

void SWayfinderMenu::ChangeCameraPage(int32 Target)
{
    // Remember the corresponding links so Esc follows the same route
    // from a tab as it does from the original keyboard links.
    CameraRow=(Target==2 || Target==4) ? 6 : 5;
    ResponseRow=Target==4 ? 4 : 2;
    GazePage=Target;
    Show(Page);
}
