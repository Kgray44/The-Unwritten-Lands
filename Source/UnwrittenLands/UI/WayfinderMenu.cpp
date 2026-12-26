#include "WayfinderMenu.h"
#include "../LanternHollow.h"
#include "../WildwoodStudio/StudioRoute.h"
#include "Misc/App.h"
#include "../Verdant/LanternPalette.h"
#include "WayfinderLens.h"
#include "Framework/Application/SlateApplication.h"
#include "../Homestead/Homestead.h"
#include "../Driftwood/Dugout.h"
#include "../Verdant/ForestAssets.h"
#include "../Verdant/WoodlandDisplay.h"
#include "WayfinderII/Tide.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"

void SWayfinderMenu::Construct(const FArguments&, TSharedRef<FWayfinderSession> InSession, bool Direct)
{
    Session = InSession;
    WayfinderII::PrepareCues(*Session);
    DirectActions=Direct;
    Show(Direct ? EFieldPage::Actions : EFieldPage::Home);
    if (!Session->Preferences->Options.ReducedMotion && Session->HUD->RevealSeconds > 0.f)
    {
        SetRenderOpacity(.35f);
        RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWayfinderMenu::Reveal));
    }
}

void SWayfinderMenu::Add(FString Label, TFunction<void()> Action, FString Value)
{
    Rows.Add({MoveTemp(Label), MoveTemp(Value), MoveTemp(Action), nullptr, {}, nullptr});
}

void SWayfinderMenu::Choice(FString Label, TFunction<void(int32)> Change, FString Value)
{
    Add(MoveTemp(Label), [Change]{ Change(1); }, MoveTemp(Value));
    Rows.Last().Change = MoveTemp(Change);
}

FReply SWayfinderMenu::OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event)
{
    if (LiveFitting || ChartOpen || CompassOpen) return FReply::Unhandled();
    const FKey Key = Event.GetKey();
    const bool Left = Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left;
    const bool Right = Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right;
    if ((Left || Right) && Rows.IsValidIndex(Focus) && FieldBreak!=INDEX_NONE)
    {
        int32 Target=Focus;
        if (Page==EFieldPage::Valleys)
        {
            if (Focus>=10) Target=Right ? (Focus+1)%Rows.Num() : Focus==10 ? 7 : Focus-1;
            else if (Focus==0) Target=Right ? 1 : 7;
            else Target=1+(Focus-1+(Right ? 3 : 6))%9;
        }
        else if (Focus>=FieldFooter) Target=Right ? Rows.Num()-1 : FieldFooter;
        else
        {
            const int32 Row=Focus>=FieldBreak ? Focus-FieldBreak : FMath::Max(0,Focus-1);
            const int32 First=Right ? FieldBreak : 1,End=Right ? FieldFooter : FieldBreak;
            for (int32 N=0;N<End-First;++N)
            {
                const int32 Candidate=First+(Row+N)%(End-First);
                if (Rows[Candidate].Execute) { Target=Candidate; break; }
            }
        }
        FocusRow(Target);
        return FReply::Handled();
    }
    if (InSettings())
    {
        const bool Next=Key==EKeys::PageDown || Key==EKeys::Gamepad_RightShoulder;
        if (Next || Key==EKeys::PageUp || Key==EKeys::Gamepad_LeftShoulder)
        {
            if (!Event.IsRepeat()) MoveSection(Next ? 1 : -1);
            return FReply::Handled();
        }
        if (Page==EFieldPage::Settings && Focus>=Sections.Num() &&
            (Key==EKeys::Home || Key==EKeys::Gamepad_FaceButton_Top))
        {
            if (!Event.IsRepeat()) FocusRow(Category);
            return FReply::Handled();
        }
        if (Page==EFieldPage::Settings && Focus>=Sections.Num() &&
            (Key==EKeys::End || Key==EKeys::Gamepad_FaceButton_Left))
        {
            // Focus only. Changing and committing a preference remain separate.
            if (!Event.IsRepeat()) FocusRow(QuickApply);
            return FReply::Handled();
        }
        if (Page==EFieldPage::Settings && Right && Focus<Sections.Num())
        {
            if (!Event.IsRepeat()) FocusRow(Sections.Num());
            return FReply::Handled();
        }
        if (Page==EFieldPage::Settings && Left && Focus>=Sections.Num() && !Rows[Focus].Change)
        {
            FocusRow(Category);
            return FReply::Handled();
        }
        if (Page==EFieldPage::Graphics && (Key==EKeys::LeftBracket || Key==EKeys::RightBracket ||
            Key==EKeys::Gamepad_FaceButton_Left || Key==EKeys::Gamepad_FaceButton_Top))
        {
            if (!Event.IsRepeat())
            {
                const bool Advance=Key==EKeys::RightBracket || Key==EKeys::Gamepad_FaceButton_Top;
                QualityPage=(QualityPage+(Advance ? 1 : 4))%5;
                Show(Page,0);
            }
            return FReply::Handled();
        }
        if (Page==EFieldPage::Camera && FWayfinderOptions::GazeTrial() &&
            (Key==EKeys::LeftBracket || Key==EKeys::RightBracket))
        {
            if (!Event.IsRepeat()) ChangeCameraPage((GazePage+CameraTabCount()+(Key==EKeys::RightBracket ? 1 : -1))%CameraTabCount());
            return FReply::Handled();
        }
    }
    if ((!Left && !Right) || !Rows.IsValidIndex(Focus) || !Rows[Focus].Change) return FReply::Unhandled();
    auto Change = Rows[Focus].Change;
    Change(Left ? -1 : 1);
    return FReply::Handled();
}

void SWayfinderMenu::Ask(FString Prompt, FString Yes, TFunction<void()> Action)
{
    ReturnTo = Page;
    ReturnRow = Focus;
    Question = MoveTemp(Prompt);
    Accept = MoveTemp(Yes);
    Pending = MoveTemp(Action);
    Show(EFieldPage::Confirm);
}

void SWayfinderMenu::Show(EFieldPage Next, int32 Preferred)
{
    if (!Session->HUD.IsValid() || !Session->PC.IsValid()) return;
    if(CompassOwnerPage&&Next==EFieldPage::Home){ResumeCompassManual();return;}
    Building = true;
    WoodlandPreview.Reset();
    WoodlandRow=INDEX_NONE;
    CancelRead();
    ++Generation;
    FieldBreak=FieldFooter=INDEX_NONE;
    GameplayTileStart=GameplayTileEnd=INDEX_NONE;
    GameplayOpening=Next!=Page&&(Next==EFieldPage::FieldInventory||Next==EFieldPage::FieldCrafting);
    // Remember the parent before rebuilding the rows. A validation error
    // refreshes Write in place and must not replace the original return path.
    if (Next == EFieldPage::Write && Page != EFieldPage::Write)
    {
        NoteFrom = Page;
        DraftRow = Focus;
    }
    if (Next == EFieldPage::Read && Page == EFieldPage::Notes) NoteRow = Focus;
    if (Next == EFieldPage::Print && Page == EFieldPage::Album) AlbumRow = Focus;
    if (Next == EFieldPage::KeepDisplay) ReturnRow = Focus;
    if (Next == EFieldPage::Controls && !BindingGroup.IsEmpty() && !Capturing.IsValid())
        Preferred = BindingRow;
    if (Next != EFieldPage::Print) { PrintImage.Reset(); OpeningPrint=false; }
    if (Next==EFieldPage::Journal && (Page==EFieldPage::Print || Page==EFieldPage::Album ||
        (Page==EFieldPage::Write && NoteFrom==EFieldPage::Print)))
    {
        Archive.Reset();
        SelectedPrint.Reset();
        PrintStatus.Reset();
        PrintSize.Reset();
        ScanPhotographs=true;
    }
    Folio.Reset();
    if (Next==EFieldPage::Settings && Page!=Next && Page!=EFieldPage::Confirm)
    {
        Draft=Session->Preferences->Options;
        SaveError.Reset();
    }
    const bool ReturnToSighting=Next==EFieldPage::Actions && Page==EFieldPage::Write && NoteFrom==Next;
    const auto PreviousSubject=ObservedSubject;
    const FGuid PreviousWorld=ObservedWorld;
    const auto PreviousObserver=ObservedBy;
    if (Next==EFieldPage::Actions) ObservedSubject.Reset();
    if (Next!=EFieldPage::Confirm) Discarding=false;
    Page = Next;
    Rows.Reset();
    MeterWidgets.Reset();
    Detail.Reset();
    Kicker = TEXT("WINDWARD     /     ") + Session->SessionLabel();
    BuildPage();
    HasRowHints=Rows.ContainsByPredicate([](const FFieldRow& Row){ return !Row.Hint.IsEmpty() || !!Row.Check; });
    if (ReturnToSighting)
    {
        // Field actions do not pause wildlife. A gesture may now occupy
        // the old row, or a different animal may have entered the view.
        const bool Same=ObservedSubject.IsSet() && ObservedSubject==PreviousSubject && ObservedWorld==PreviousWorld &&
            PreviousObserver.IsValid() && ObservedBy==PreviousObserver;
        Preferred=Same ? Rows.IndexOfByPredicate([](const FFieldRow& R){return R.Label==TEXT("Observe wildlife");}) : INDEX_NONE;
        if (Preferred==INDEX_NONE) Preferred=Rows.Num()-1;
    }
    // Never inherit the index of an unrelated action as consent.
    if (Page==EFieldPage::Actions && Rows.ContainsByPredicate([](const FFieldRow& Row){return Row.RequiresConsent;}))
        Preferred=Rows.Num()-1;
    Focus = INDEX_NONE;
    Compose();
    Building = false;
    if (Rows.IsValidIndex(Preferred) && Rows[Preferred].Execute) FocusRow(Preferred);
    else Step(1);
}

EActiveTimerReturnType SWayfinderMenu::Reveal(double Now, float)
{
    if (!Session->HUD.IsValid()) return EActiveTimerReturnType::Stop;
    if (Opened == 0.) Opened = Now;
    const float Fraction = FMath::Clamp(float(Now - Opened) / FMath::Max(.001f, Session->HUD->RevealSeconds), 0.f, 1.f);
    SetRenderOpacity(1.f - .65f * FMath::Square(1.f - Fraction));
    return Fraction < 1.f ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}

void SWayfinderMenu::Settings()
{
    Title = TEXT("Interface");
    Kicker = TEXT("SETTINGS     /     ACCESSIBILITY");
    Detail = FString::Printf(TEXT("Local to this player. Press %s for a clean view."),*Session->PC->KeyLabel(EKeys::P));
    if (FWayfinderOptions::GazeTrial()) Detail += TEXT(" Reducing menu motion also steadies the camera.");
    const TCHAR* Modes[] = {TEXT("Immersive"), TEXT("Explorer"), TEXT("Expedition")};
    auto Switch = [](bool On){ return On ? TEXT("On") : TEXT("Off"); };
    Choice(TEXT("Field display"), [this](int32 D){
        Draft.Mode = EWayfinderMode((int32(Draft.Mode)+D+3)%3);
        Show(Page, Focus);
    }, Modes[int32(Draft.Mode)]);
    Accessibility();
    Add(TEXT("Inspection grid"), [this]{ Draft.Grid = !Draft.Grid; Show(Page, Focus); }, Switch(Draft.Grid));
    if (!Session->HUD->LegacyActions())
    {
        GestureRow=Rows.Num();
        if (Session->GestureInput==WayfinderII::EGestureInput::Protected)
        {
            Add(TEXT("Gesture input"),nullptr,TEXT("Hold (read-only)"));
            Detail=TEXT("Gesture preferences could not be read. The original file is protected.");
        }
        else
        {
            Add(TEXT("Gesture input"),[this]{
                LeaveSettings([this]{
                    Draft=Session->Preferences->Options;
                    PressDraft=Session->PressToOpen();
                    GestureError.Reset();
                    Show(EFieldPage::GestureInput);
                });
            },Session->PressToOpen() ? TEXT("Press") : TEXT("Hold"));
            Rows.Last().Hint=TEXT("Choose how to open and confirm gestures. This setting saves separately.");
        }
    }
    Add(TEXT("Reset interface"), [this]{
        const FWayfinderOptions Defaults;
        Draft.Mode=Defaults.Mode;
        Draft.Scale=Defaults.Scale;
        Draft.HighContrast=Defaults.HighContrast;
        Draft.ReducedMotion=Defaults.ReducedMotion;
        Draft.Grid=Defaults.Grid;
        Show(Page, Focus);
    });
    if (Session->Preferences->CanWrite)
        Add(TEXT("Apply"), [this]{
            if (Session->Preferences->Apply(Draft)) SavedSettings();
            else { SaveError = TEXT("Could not write your preferences. Previous settings remain active."); Show(Page, Focus); }
        });
    else Detail = TEXT("Unknown or damaged settings. File preserved. Defaults are in use.");
    if (!SaveError.IsEmpty()) Detail = SaveError;
    Add(TEXT("Cancel"), [this]{ Back(); });
}

void SWayfinderMenu::BuildPage()
{
    switch (Page)
    {
    case EFieldPage::Actions:
    case EFieldPage::Invite:
    case EFieldPage::Equipment:
        ActionsPage();
        break;
    case EFieldPage::Home:
    {
        if(WildwoodStudio::Visiting(Session->PC->GetWorld()))
        {
            const auto* Site=Session->Island();
            Title=WildwoodStudio::HanamiPreview05Owner()?TEXT("Hanami - Rosewater art feedback preview 05"):WildwoodStudio::HanamiPreview04Owner()?TEXT("Hanami - Rosewater feedback preview 04"):WildwoodStudio::HanamiAttendedPreviewEnabled(Session->PC->GetWorld())?TEXT("Hanami - Rosewater research preview"):WildwoodStudio::HanamiYoshinoCommandScope()?TEXT("Hanami - Rosewater first walk"):TEXT("Wildwood Studio");
            Detail=Site&&Site->Ready?TEXT("Independent procedural woodland. This studio visit never writes a journey."):TEXT("Studio terrain or artwork could not be admitted. Return safely to Windward.");
            if(Site&&Site->Ready&&Session->IsReady())Add(TEXT("Resume"),[this]{Session->HUD->CloseFieldMenu();});
            Add(TEXT("Return to Windward"),[this]{Ask(TEXT("Leave this independent studio visit? Earlier journeys stay intact."),
                TEXT("Leave Wildwood Studio"),[this]{auto* PC=Session->PC.Get();if(!PC||!WildwoodStudio::Visiting(PC->GetWorld()))return;
                    Session->HUD->CloseFieldMenu();UGameplayStatics::OpenLevel(PC,WildwoodStudio::Level,true);});});
            Add(TEXT("Settings"),[this]{
                OpenCompassManual();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                if(!FApp::IsUnattended()&&Session&&Session->PC.IsValid()&&Session->Preferences.IsValid()&&WildwoodStudio::HanamiAttendedPreviewEnabled(Session->PC->GetWorld()))
                    UE_LOG(LogTemp,Display,TEXT("COMPASS_HANAMI_PAUSE_ROUTE compass_open=%d actual_enabled=%d actual_audio=%d no_flight_claim=1"),int32(CompassOpen),int32(Session->Preferences->ShowGliderVario),Session->Preferences->GliderVarioAudio);
#endif
            });
            break;
        }
        if (LanternHollow::Visiting(Session->PC->GetWorld()))
        {
            Title=TEXT("Lantern Hollow");
            Detail=TEXT("The original art reference. This visit does not change saved journeys.");
            Add(TEXT("Resume"), [this]{ Session->HUD->CloseFieldMenu(); });
            Add(TEXT("Return to Windward"), [this]{
                Ask(TEXT("Leave the Hollow? This walk is not saved."),TEXT("Return to Windward"), [this]{
                    auto* PC=Session->PC.Get();
                    if (!PC || !LanternHollow::Visiting(PC->GetWorld())) return;
                    Session->HUD->CloseFieldMenu();
                    UGameplayStatics::OpenLevel(PC,LanternHollow::Home,true);
                });
            });
            Add(TEXT("Settings"), [this]{ OpenCompassManual(); });
            break;
        }
        if (const auto* Site=Session->Island(); Site && Site->LanternComparison)
        {
            Title=TEXT("Wildwood \u2014 Lantern Hollow");
            Detail=TEXT("The same wilderness with Lantern Hollow artwork. Comparison only; no journey saved.");
            Add(TEXT("Resume"), [this]{ Session->HUD->CloseFieldMenu(); });
            Add(TEXT("Return to Windward"), [this]{
                Ask(TEXT("End this comparison? Your saved journeys stay intact."),TEXT("Leave Wildwood"), [this]{
                    auto* PC=Session->PC.Get();
                    if (!PC || !Session->Island() || !Session->Island()->LanternComparison) return;
                    Session->HUD->CloseFieldMenu();
                    UGameplayStatics::OpenLevel(PC,TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward"),true);
                });
            });
            Add(TEXT("Settings"), [this]{ OpenCompassManual(); });
            break;
        }
        if (const auto* Site=Session->Island(); Site && Site->FirstValley)
        {
            Title=TEXT("First Valley");
            Detail=TEXT("Walking preview   ·   This visit is separate from saved journeys.");
            Add(TEXT("Resume"), [this]{ Session->HUD->CloseFieldMenu(); });
            Add(TEXT("Return to Windward"), [this]{
                Ask(TEXT("End this walk and return to Windward? Your saved journeys stay intact."),
                    TEXT("Leave First Valley"), [this]{
                        auto* PC=Session->PC.Get();
                        if (!PC || !Session->Island() || !Session->Island()->FirstValley) return;
                        Session->HUD->CloseFieldMenu();
                        UGameplayStatics::OpenLevel(PC,TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward"),true);
                    });
            });
            Add(TEXT("Settings"), [this]{ OpenCompassManual(); });
            break;
        }
        Title = TEXT("Unwritten Lands");
        const bool Ready = Session->IsReady();
        const bool Solo = Session->Solo();
        const bool Showcase = Session->PC->LocalWalkState().bShowcase;
        const TCHAR* Unavailable = Showcase ? TEXT("Outside Showcase") : TEXT("Solo only");
        const bool HasSave = Solo && !Session->PC->WaymarkPage(0,1).IsEmpty();
        Add(Session->FrontDoor ? TEXT("Enter Windward") : TEXT("Return to the world"),
            [this]{ Session->HUD->CloseFieldMenu(); });
        if (HasSave)
            Add(TEXT("Continue Journey"), [this]{ RunVisit(EWayfinderVisit::Latest); }, TEXT("Latest"));
        else Add(TEXT("Continue Journey"), nullptr, Solo ? TEXT("No saves") : Unavailable);
        if (Solo) Add(TEXT("Begin New Journey"), [this]{ RunVisit(EWayfinderVisit::New); });
        else Add(TEXT("Begin New Journey"), nullptr, Unavailable);
        Rows.Last().Hint=TEXT("Start a fresh island. Your earlier waymarks will still be in the Journal.");
        if (Solo && Session->PC->CanExploreCove())
        {
            Add(TEXT("Explore Verdant Valleys"), [this]{
                ReturnTo=Page;
                ReturnRow=Focus;
                Show(EFieldPage::Valleys);
            }, TEXT("Solo"));
            Rows.Last().Hint=TEXT("Choose a valley to start a new journey.");
        }
        Add(TEXT("Journey Together"), [this]{ Show(EFieldPage::Together); }, Session->SessionLabel());
        if (!Session->FrontDoor && !FParse::Param(FCommandLine::Get(),TEXT("LegacyLanding"))) FieldBreak=Rows.Num();
        OfferActions();
        Add(TEXT("The Explorer’s Journal"), [this]{ Show(EFieldPage::Journal); });
        Rows.Last().Hint=TEXT("Revisit a saved island, read your notes or browse your photographs.");
        if (Ready && Session->Lens.IsValid())
        {
            Add(TEXT("Through the Lens"), [this]{
                Session->HUD->Viewfinder(true);
                Feedback.Reset();
                Show(EFieldPage::Lens);
            });
            Rows.Last().Hint=AHorizonController::FieldTrial()
                ? FString::Printf(TEXT("Frame a still here or press %s while exploring to equip the field camera."),*Session->PC->KeyLabel(EKeys::B))
                : TEXT("Compose a photograph with focus, aperture and exposure controls.");
        }
        if (Ready && !Showcase) OfferFitting();
        if (Solo && Ready && !Showcase && !Session->FrontDoor)
        {
            auto* Builder=Session->PC->FindComponentByClass<UHomeBuilder>();
            if (Builder && Builder->CatalogAccess()==EHomeBlock::None && UHomeBuilder::Offers(EHomeKind::Lantern))
            {
                Add(TEXT("Build"),[this]{ Session->HUD->EnterConstruction(); },TEXT("Solo"));
                Rows.Last().Hint=TEXT("Place lights, furniture and shelter. Save your changes before leaving.");
            }
        }
        if(Solo && Ready && !Showcase && !Session->FrontDoor)
        {
            Add(TEXT("Field inventory"),[this]{Feedback.Reset();Show(EFieldPage::FieldInventory);},TEXT("Pack and custody"));
            Rows.Last().Hint=TEXT("Inspect individual materials and pack the physical supply station.");
            Add(TEXT("Field crafting"),[this]{Feedback.Reset();Show(EFieldPage::FieldCrafting);},TEXT("Workbench"));
            Rows.Last().Hint=TEXT("Place a workbench, choose your materials and weave an actual basket.");
        }
        FString WorkshopHint;
        if (Solo && Ready && !Showcase && !Session->FrontDoor && Session->HUD->WorkshopOffer(WorkshopHint))
        {
            Add(TEXT("Workshop"),[this]{ Session->HUD->EnterWorkshop(); },TEXT("Solo"));
            Rows.Last().Hint=WorkshopHint;
        }
        if (Solo && Ready && !Showcase && Session->WorldProvider)
        {
            Add(TEXT("Survey a world"),[this]{
                if (ChartOpen || LiveFitting || !Session->WorldProvider || !Session->Solo() ||
                    !Session->IsReady() || !Session->Preferences.IsValid()) return;
                CancelRead();
                WoodlandPreview.Reset();
                const uint32 Epoch=++Generation;
                const auto Weak=SharedThis(this).ToWeakPtr();
                const auto Profile=Session->Preferences;
                const auto Island=Session->Island();
                const TWeakObjectPtr<UWorld> World=Session->PC->GetWorld();
                auto Actions=Session->WorldProvider();
                Actions.Current=[Weak,Epoch,Profile,World,Island,Current=MoveTemp(Actions.Current)]{
                    const auto Menu=Weak.Pin();
                    return Menu && Menu->ChartOpen && Menu->Generation==Epoch && World.IsValid() &&
                        Profile.IsValid() && Menu->Session->Preferences==Profile &&
                        Menu->Session->PC.IsValid() && Menu->Session->PC->GetWorld()==World.Get() &&
                        Menu->Session->Island()==Island && (!Current || Current());
                };
                const auto Return=[Weak,Epoch](bool Saved){
                    const auto Menu=Weak.Pin();
                    if (!Menu || !Menu->ChartOpen || Menu->Generation!=Epoch ||
                        !Menu->Session->HUD.IsValid() || !Menu->Session->HUD->IsFieldMenuOpen() ||
                        !Menu->Session->PC.IsValid() || !Menu->Session->Preferences.IsValid()) return;
                    Menu->ChartOpen=false;
                    if(Menu->CompassOwnerPage)
                    {
                        if(!Saved){Menu->ResumeCompassManual();return;}
                        Menu->CompassOwnerPage=false;Menu->CompassPanel.Reset();
                    }
                    if (Saved) Menu->Offset=0;
                    Menu->Show(Saved ? EFieldPage::Journal : EFieldPage::Home,Saved ? 0 : Menu->HomeRow);
                    if (Saved && Menu->WaymarksBegin!=INDEX_NONE &&
                        Menu->WaymarksBegin+1<Menu->Rows.Num()-1)
                        Menu->FocusRow(Menu->WaymarksBegin+1);
                    Menu->FocusMenu();
                };
                Actions.Back=[Return]{Return(false);};
                Actions.NoSavedJourneys=Session->PC->WaymarkPage(0,1).IsEmpty();
                Actions.Saved=nullptr;
                if (!Actions.NoSavedJourneys) Actions.Saved=[Return]{Return(true);};
                ChartOpen=true;
                const auto Panel=WayfinderII::WorldPreview(Session.ToSharedRef(),MoveTemp(Actions));
                ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)[Panel];
                FSlateApplication::Get().SetKeyboardFocus(Panel);
            },TEXT("2,048 m"));
            Rows.Last().Hint=TEXT("Survey a new landscape before leaving. Previewing does not save or travel.");
        }
        FieldFooter=Rows.Num();
        Add(TEXT("Settings"), [this]{
            Draft = Session->Preferences->Options;
            SaveError.Reset();
            OpenCompassManual();
        });
        Rows.Last().Hint=TEXT("Adjust the soundscape, picture, camera movement, controls and accessibility.");
        if (Session->PC->GetWorld()->WorldType == EWorldType::Game)
            Add(TEXT("Exit"), [this]{
                Ask(Session->PC->GetNetMode() == NM_ListenServer
                    ? TEXT("End the hosted world and disconnect everyone?")
                    : TEXT("Leave the world? Unsaved progress will be lost."), TEXT("Exit game"), [this]{
                    UKismetSystemLibrary::QuitGame(Session->PC.Get(), Session->PC.Get(), EQuitPreference::Quit, false);
                });
            });
        Detail = !Ready ? TEXT("Waiting for a landing. You can return to the world at any time.")
            : Showcase ? (Session->PC->IsPaused() ? TEXT("Showcase paused. Waymarks are available in ordinary solo play.")
                                                  : TEXT("Showcase is running. Waymarks are available in ordinary solo play."))
            : Solo && !HasSave ? FString::Printf(TEXT("Press %s on dry ground to save your first waymark."),*Session->PC->KeyLabel(EKeys::K))
            : Solo ? TEXT("Save a waymark before leaving to remember this spot.")
            : TEXT("The world keeps moving. Waymarks are available in solo play.");
        if (Ready && !Showcase && Session->FrontDoor &&
            AHorizonController::Bindings().ContainsByPredicate([](const FExplorerKey& Key){return Key.Original==EKeys::G;}))
            Rows[0].Hint=Session->PressToOpen() && !Session->HUD->LegacyActions() ?
                FString::Printf(TEXT("Press %s for gestures. Aim and confirm with Enter or A. Press %s for your field guide."),
                    *Session->PC->KeyLabel(EKeys::G),*Session->PC->KeyLabel(EKeys::H)) :
                FString::Printf(TEXT("Hold %s and aim for gestures. Release to choose. Press %s for your field guide."),
                *Session->PC->KeyLabel(EKeys::G),*Session->PC->KeyLabel(EKeys::H));
        break;
    }
    case EFieldPage::Journal:
    {
        Title = TEXT("Explorer’s Journal");
        Kicker = TEXT("WINDWARD     /     PRIVATE");
        Add(TEXT("Field notes"), [this]{ Notebook=ENotebook::All; NotesOffset = 0; Show(EFieldPage::Notes); }, TEXT("Private"));
        Rows.Last().Hint=TEXT("Write about a place you found or revisit an earlier entry. Your notes stay on this device.");
        Add(TEXT("Photographs"), [this]{ ScanPhotographs=true; PrintOffset=0; Show(EFieldPage::Album); }, TEXT("Local"));
        Rows.Last().Hint=TEXT("Browse photographs, keep favorites, organize albums or export a clean image.");
        OfferChart();
        if (!Session->FrontDoor && Session->Solo() && Session->IsReady())
        {
            auto* Mooring=Session->PC->GetWorld()->GetSubsystem<UDriftwoodTrial>();
            if (Mooring && Mooring->Moored())
            {
                const bool Show=!Mooring->Guiding();
                const TWeakObjectPtr<ADugout> Hull=Mooring->Moored();
                Add(Show ? TEXT("Find the canoe") : TEXT("Hide canoe bearing"),[this,Hull,Show]{
                    if (!Session->PC.IsValid() || !Session->Solo() || !Session->IsReady()) return;
                    auto* Current=Session->PC->GetWorld()->GetSubsystem<UDriftwoodTrial>();
                    if (Current && Current->Guide(Hull.Get(),Show)) Session->HUD->CloseFieldMenu();
                    else Feedback=TEXT("The canoe is no longer here.");
                },TEXT("This island"));
                Rows.Last().Hint=Show ? TEXT("Follow the bearing on foot. Choose your own path to a clear bank.")
                                      : TEXT("Remove the bearing from your view.");
            }
        }
        Journal();
        WaymarksBegin=Rows.Num();
        Detail = TEXT("Waymarks are available in ordinary solo play.");
        if (Session->Solo())
        {
            auto Saved = Session->PC->WaymarkPage(Offset, 5);
            if (Saved.IsEmpty() && Offset)
            {
                Offset = 0;
                Saved = Session->PC->WaymarkPage(Offset, 5);
            }
            Detail = Saved.IsEmpty() ? TEXT("Save your first waymark on dry ground.")
                : TEXT("Newest first, in UTC. Compatibility is checked on arrival. Earlier waymarks stay intact.");
            const auto Walker = Session->PC->LocalWalkState();
            if (Walker.bCanSave || Walker.CooldownSeconds > 0.f)
            {
                Add(TEXT("Save this spot"), [this]{ RunVisit(EWayfinderVisit::Save); }, TEXT("Dry ground"));
                Rows.Last().Hint=TEXT("Leave a waymark here. Earlier waymarks and their islands stay in the Journal.");
            }
            else Add(TEXT("Save this spot"), nullptr, TEXT("Find dry ground"));
            const int32 FirstWaymark=Rows.Num();
            for (int32 I = 0; I < FMath::Min(4, Saved.Num()); ++I)
            {
                const auto& Entry = Saved[I];
                Add(Entry.SavedUtc.GetTicks() ? Entry.SavedUtc.ToString(TEXT("%Y-%m-%d   %H:%M:%S"))
                    : TEXT("Undated waymark"), [this, Slot=Entry.SlotId]{ RunVisit(EWayfinderVisit::Selected, Slot); },
                    Entry.Number == 1 ? TEXT("Latest") : FString::Printf(TEXT("No. %d"), Entry.Number));
                Rows.Last().Hint=TEXT("Return to this waymark. Times are in UTC. Save your current position before leaving.");
            }
            if (Offset) Add(TEXT("Newer waymarks"), [this,FirstWaymark]{ Offset -= 4; Show(Page,FirstWaymark); });
            if (Saved.Num() > 4) Add(TEXT("Older waymarks"), [this,FirstWaymark]{ Offset += 4; Show(Page,FirstWaymark); });
        }
        Add(TEXT("Back"), [this]{ Back(); });
        break;
    }
    case EFieldPage::Wardrobe:
    case EFieldPage::OutfitName: WardrobePage(); break;
    case EFieldPage::Album:
    case EFieldPage::Print: Album(); break;
    case EFieldPage::Notes:
    case EFieldPage::Write:
    case EFieldPage::Read:
        Notes();
        break;
    case EFieldPage::Settings:
    case EFieldPage::Look:
    case EFieldPage::Glider:
    case EFieldPage::Audio:
    case EFieldPage::Camera:
    case EFieldPage::Controls:
        OptionsPage();
        break;
    case EFieldPage::Graphics: Graphics(); break;
    case EFieldPage::KeepDisplay:
    case EFieldPage::Display: Video(); break;
    case EFieldPage::Interface: Settings(); break;
    case EFieldPage::GestureInput: GestureSettings(); break;
    case EFieldPage::Performance: PerformancePage(); break;
    case EFieldPage::Tuning: Tuning(); break;
    case EFieldPage::MaterialPractice: MaterialPractice(); break;
    case EFieldPage::FieldInventory: case EFieldPage::FieldCrafting: GameplayMaterials(); break;
    case EFieldPage::Developer:
    case EFieldPage::Weather:
    case EFieldPage::Faces:
    case EFieldPage::Inspect: Developer(); break;
    case EFieldPage::Frame:
    case EFieldPage::Lens: LensPage(); break;
    case EFieldPage::Together:
    {
        Title = TEXT("Journey Together");
        const auto* State = Session->PC->GetWorld()->GetGameState();
        Detail = Session->PC->GetNetMode() == NM_Standalone
            ? TEXT("You are exploring solo. Hosting and joining from this book are unavailable.")
            : Session->IsReady() ? TEXT("Landed. Only the host can change the weather.")
                                 : TEXT("Waiting for the host and a safe landing.");
        if (State)
            Add(TEXT("Players in this world"), nullptr, FString::FromInt(State->PlayerArray.Num()));
        OfferActions();
        if (Session->FrontDoor && Session->IsReady() && Session->PC->GetNetMode()==NM_Standalone)
            Add(TEXT("Enter Windward"),[this]{ Session->HUD->CloseFieldMenu(); },TEXT("Solo"));
        Add(TEXT("Back"), [this]{ Back(); });
        break;
    }
    case EFieldPage::Valleys:
        Title = TEXT("Choose a valley");
        // Keep the travel warning visible for mouse and keyboard focus.
        Detail = TEXT("Valleys save your arrival except walking and art comparisons. Unsaved progress here will be lost.");
        Add(TEXT("Cancel"), [this]{ Back(); });
        Add(TEXT("Verdant Cove"), [this]{ RunVisit(EWayfinderVisit::Cove); }, TEXT("Spruce forest"));
        Add(TEXT("Birch Strand"), [this]{ RunVisit(EWayfinderVisit::Birch); }, TEXT("Birch grove"));
        Add(TEXT("Amber Bluff"), [this]{ RunVisit(EWayfinderVisit::Bluff); }, TEXT("Open meadow"));
        Add(TEXT("Glacier Shelf"), [this]{ RunVisit(EWayfinderVisit::Shelf); }, TEXT("High rock walls"));
        Add(TEXT("Tidal Sound"), [this]{ RunVisit(EWayfinderVisit::Sound); }, TEXT("Wide estuary"));
        Add(TEXT("River Gorge"), [this]{ RunVisit(EWayfinderVisit::Gorge); }, TEXT("Wooded valley"));
        WoodlandRow=Rows.Num();
        Add(TEXT("Wildwood"), [this]{ RunVisit(EWayfinderVisit::Wildwood); }, TEXT("Mixed forest"));
        if(WildwoodStudio::ProjectEnabled(Session->PC->GetWorld())&&WildwoodStudio::HanamiYoshinoCommandScope())
            Add(WildwoodStudio::HanamiReviewedOwner()?TEXT("Hanami"):WildwoodStudio::HanamiLocalAttendedCommandScope()?TEXT("Hanami - Rosewater"):TEXT("Hanami - Rosewater first walk"),[this]{Ask(TEXT("Visit the isolated flowering grove? This is a private qualification of the mapped Rosewater Hollow candidate, not a finished biome. The visit is not saved."),
                TEXT("Enter Hanami"),[this]{auto* PC=Session->PC.Get();if(!PC||!WildwoodStudio::ProjectEnabled(PC->GetWorld())||!WildwoodStudio::HanamiYoshinoCommandScope()||!PC->CanExploreCove())return;
                    Session->HUD->CloseFieldMenu();UGameplayStatics::OpenLevel(PC,WildwoodStudio::Level,true,WildwoodStudio::HanamiLocalVisitOption());});},
                WildwoodStudio::HanamiReviewedOwner()?TEXT("Rosewater Hollow / no save"):TEXT("Flowering grove / independent no save"));
        else if(WildwoodStudio::ProjectEnabled(Session->PC->GetWorld()))
            Add(TEXT("Wildwood Studio"),[this]{Ask(TEXT("Enter the independent studio forest? This is new procedural geography, not the original Wildwood. The visit is not saved."),
                TEXT("Enter Wildwood Studio"),[this]{auto* PC=Session->PC.Get();if(!PC||!WildwoodStudio::ProjectEnabled(PC->GetWorld())||!PC->CanExploreCove())return;
                    Session->HUD->CloseFieldMenu();UGameplayStatics::OpenLevel(PC,WildwoodStudio::Level,true,WildwoodStudio::Option);});},
                TEXT("Independent forest / no save"));
        Add(TEXT("High Corrie"), [this]{ RunVisit(EWayfinderVisit::Corrie); }, TEXT("Glacial bowl"));
        Add(TEXT("Wildwood Ridge"), [this]{ RunVisit(EWayfinderVisit::Ridge); }, TEXT("Glacial spurs"));
        if (Session->Solo() && Verdant::Lantern::Available())
            Add(TEXT("Wildwood \u2014 Lantern Hollow"), [this]{ RunVisit(EWayfinderVisit::WildwoodLantern); }, TEXT("Same geography / no save"));
        if (Session->Solo() && Verdant::Wildwood::WoodyBanks() && Verdant::Wildwood::ShowMidstory() &&
            !Verdant::Wildwood::ReviewLayer(TEXT("WoodlandBelt")))
            Add(TEXT("Wildwood Riverbank"), [this]{ RunVisit(EWayfinderVisit::Riverbank); }, TEXT("Wooded creek"));
        if (Session->Solo() && Session->PC->GetWorld()->GetMapName().EndsWith(TEXT("L_Windward")))
        {
            Add(TEXT("First Valley"), [this]{
                const int From=ReturnRow;
                Ask(TEXT("Start a forest walk to the falls? This preview ends your current visit and does not save. Earlier journeys stay intact."),
                    TEXT("Walk into First Valley"), [this]{
                        auto* PC=Session->PC.Get();
                        if (!PC || !Session->Solo() || !Session->IsReady() || !PC->CanExploreCove()) return;
                        Session->HUD->CloseFieldMenu();
                        UGameplayStatics::OpenLevel(PC,TEXT("/Game/UnwrittenLands/Worlds/Maps/L_Windward"),true,TEXT("FirstValley01"));
                    });
                ReturnTo=EFieldPage::Home;
                ReturnRow=From;
            },TEXT("Preview"));
            if (LanternHollow::Available()) Add(TEXT("Lantern Hollow"), [this]{
                Ask(TEXT("Walk the original Lantern Hollow art reference? Unsaved work here will be lost; earlier journeys stay intact."),
                    TEXT("Enter Lantern Hollow"),[this]{
                        auto* PC=Session->PC.Get();
                        if (!PC || !Session->Solo() || !Session->IsReady() || !PC->CanExploreCove() || !LanternHollow::Available()) return;
                        Session->HUD->CloseFieldMenu();
                        UGameplayStatics::OpenLevel(PC,LanternHollow::Level,true);
                    });
            },TEXT("Reference / no save"));
        }
        break;
    case EFieldPage::Confirm:
        Title = Discarding ? TEXT("Discard changes?") : ReturnTo==EFieldPage::Controls ? TEXT("Keybinds") :
            ReturnTo==EFieldPage::Developer || ReturnTo==EFieldPage::Faces ? TEXT("World settings") : TEXT("Before you leave");
        if (ReturnTo == EFieldPage::Journal) Title = TEXT("Revisit a waymark?");
        Detail = Question;
        Add(TEXT("Cancel"), [this]{ Back(); });
        Add(Accept, [this]{
            auto Action = MoveTemp(Pending);
            if (Action) Action();
        });
        break;
    case EFieldPage::Working:
        Title = TEXT("Waymarks");
        Detail = TEXT("Preparing your request…");
        Add(TEXT("Cancel"), [this]{ Back(); });
        break;
    case EFieldPage::Receipt:
        Title = TEXT("Waymarks");
        Detail = Receipt;
        Add(TEXT("Return to the world"), [this]{ Session->HUD->CloseFieldMenu(); });
        Add(TEXT("View journal"), [this]{ Show(EFieldPage::Journal); });
        if (Session->Solo() && Session->PC->WaymarkPage(0,2).Num() > 1)
            Add(TEXT("Try earlier waymark"), [this]{ RunVisit(EWayfinderVisit::Earlier); });
        break;
    }
}

void SWayfinderMenu::RunVisit(EWayfinderVisit Operation, FString Slot)
{
    const bool Save = Operation == EWayfinderVisit::Save;
    auto Start = [this, Slot, Operation]{
        Travel = Operation;
        Destination = Slot;
        // Transfer only this request's preload to the ticker. Other pages
        // release their hints immediately, including on cancellation.
        TSharedPtr<FStreamableHandle> Forest;
        TSharedPtr<FWoodlandReturn> TerrainTicket;
        if ((Operation==EWayfinderVisit::Wildwood || Operation==EWayfinderVisit::WildwoodLantern || Operation==EWayfinderVisit::Corrie ||
             Operation==EWayfinderVisit::Ridge || Operation==EWayfinderVisit::Riverbank) && Session->Solo())
        {
            Forest=WoodlandPreview ? MoveTemp(WoodlandPreview) : Verdant::Wildwood::PrefetchTrees();
            TerrainTicket=Session->PC->PrepareWoodland(Operation==EWayfinderVisit::Riverbank ?
                ECoveRoute::Riverbank : Operation==EWayfinderVisit::WildwoodLantern ? ECoveRoute::WildwoodLantern : Operation==EWayfinderVisit::Wildwood ?
                ECoveRoute::Wildwood : Operation==EWayfinderVisit::Ridge ? ECoveRoute::Ridge : ECoveRoute::Corrie);
        }
        Show(EFieldPage::Working);
        RequestTimer = FTSTicker::GetCoreTicker().AddTicker(
            FTickerDelegate::CreateSP(this, &SWayfinderMenu::CommitVisit, MoveTemp(Forest), MoveTemp(TerrainTicket)),.12f);
    };
    if (Save)
    {
        ReturnTo = Page;
        ReturnRow = Focus;
        Start();
        return;
    }
    if (Operation==EWayfinderVisit::Cove || Operation==EWayfinderVisit::Birch || Operation==EWayfinderVisit::Bluff ||
        Operation==EWayfinderVisit::Shelf || Operation==EWayfinderVisit::Sound || Operation==EWayfinderVisit::Gorge ||
        Operation==EWayfinderVisit::Wildwood || Operation==EWayfinderVisit::WildwoodLantern || Operation==EWayfinderVisit::Corrie || Operation==EWayfinderVisit::Ridge ||
        Operation==EWayfinderVisit::Riverbank)
    {
        // The valley picker is the confirmation page, with Cancel focused.
        if (Page==EFieldPage::Valleys) Start();
        return;
    }
    const FString DestinationLabel=Operation==EWayfinderVisit::Selected && Rows.IsValidIndex(Focus)
        ? TEXT("Travel to ")+Rows[Focus].Label+TEXT(" UTC?") : FString(TEXT("Return to your latest waymark?"));
    Ask(Operation == EWayfinderVisit::New
        ? TEXT("Create an island and save its arrival? This visit will end. Earlier waymarks stay intact.")
        : DestinationLabel+TEXT(" Your current position will not be saved."), Operation == EWayfinderVisit::New
        ? TEXT("Begin New Journey") : TEXT("Travel"), Start);
}

bool SWayfinderMenu::CommitVisit(float,TSharedPtr<FStreamableHandle> Forest,TSharedPtr<FWoodlandReturn> TerrainTicket)
{
    // The working page remains cancellable while only immutable numbers
    // are being prepared. Do not transfer authority or save on completion.
    if (TerrainTicket && Page==EFieldPage::Working && Session->HUD.IsValid() &&
        Session->HUD->IsFieldMenuOpen() && Session->Solo() && Session->PC->PreparingWoodland(*TerrainTicket)) return true;
    RequestTimer.Reset();
    if (Page != EFieldPage::Working || !Session->HUD.IsValid() || !Session->HUD->IsFieldMenuOpen())
        return false;
    if (!Session->Solo()) Result(TEXT("No solo landing available. No request sent."));
    else
    {
        if (Travel==EWayfinderVisit::Wildwood || Travel==EWayfinderVisit::Corrie || Travel==EWayfinderVisit::Ridge ||
            Travel==EWayfinderVisit::Riverbank)
            UE_LOG(LogTemp,Display,TEXT("WILDWOOD_TRAVEL requested=%d resident=%d"),
                int(Forest.IsValid()),int(Forest && Forest->HasLoadCompleted()));
        Session->Visit(Travel, Destination,TerrainTicket.Get());
        const auto State = Session->PC->LocalWalkState();
        if (State.bJourneySucceeded) Offset = 0;
        Result(State.JourneyMessage);
        // A timer can replace the book after the layout pass, just before paint.
        SlatePrepass(GetCachedGeometry().GetAccumulatedLayoutTransform().GetScale());
    }
    return false;
}

void SWayfinderMenu::Result(FString Text)
{
    Receipt = Text.IsEmpty() ? TEXT("No confirmation received. Check your waymarks.") : MoveTemp(Text);
    Show(EFieldPage::Receipt);
}

void SWayfinderMenu::Back()
{
    if (!Session->HUD.IsValid()) return;
    const auto KeepAlive = SharedThis(this);
    FTSTicker::RemoveTicker(RequestTimer);
    RequestTimer.Reset();
    Pending = nullptr;
    if (Fitting) { WardrobeBack(); return; }
    if (Page==EFieldPage::Controls && !BindingGroup.IsEmpty())
    {
        Capturing=FKey();
        BindingGroup.Reset();
        BindingNote.Reset();
        Show(Page, GroupRow);
        return;
    }
    if (Page==EFieldPage::GestureInput)
    {
        GestureError.Reset();
        Show(EFieldPage::Interface,GestureRow);
        return;
    }
    if (Page == EFieldPage::MaterialPractice) { Feedback.Reset(); Show(MaterialHistoryReturn,MaterialHistoryReturn==EFieldPage::Developer?Tool:0); return; }
    if(Page==EFieldPage::FieldInventory||Page==EFieldPage::FieldCrafting){Feedback.Reset();Show(EFieldPage::Home,HomeRow);return;}
    if (Page == EFieldPage::Invite || Page == EFieldPage::Equipment)
    {
        Show(EFieldPage::Actions,ActionRow);
        return;
    }
    if (Page == EFieldPage::Actions)
    {
        if (DirectActions) Session->HUD->CloseFieldMenu();
        else
        {
            Session->HUD->SetActionBook(false);
            Show(ActionParent,ParentRow);
        }
        return;
    }
    if (Page == EFieldPage::Camera && GazePage)
    {
        // Back steps up within the same draft. Only Apply and Cancel exit it.
        const bool Nested = GazePage==3 || GazePage==4;
        GazePage = Nested ? GazePage-2 : 0;
        Show(Page,Nested ? ResponseRow : CameraRow);
        return;
    }
    if (Page == EFieldPage::Home) Session->HUD->CloseFieldMenu();
    else if (Page == EFieldPage::Confirm || Page == EFieldPage::Valleys || Page == EFieldPage::Working) Show(ReturnTo, ReturnRow);
    else if (Page == EFieldPage::Write)
    {
        FocusMenu();
        // The print texture was released when its page closed. Reopen only
        // the selected print, with the existing missing-file fallback.
        if (NoteFrom == EFieldPage::Print) { LoadPrint(DraftRow); return; }
        if (NoteFrom == EFieldPage::Lens) Session->HUD->Viewfinder(true);
        Show(NoteFrom, DraftRow);
    }
    else if (Page == EFieldPage::Read) Show(EFieldPage::Notes, NoteRow);
    else if (Page == EFieldPage::Notes || Page==EFieldPage::Album) Show(EFieldPage::Journal,JournalRow);
    else if (Page == EFieldPage::Print) Show(EFieldPage::Album, AlbumRow);
    else if (Page == EFieldPage::Frame) Show(EFieldPage::Lens,1);
    else if (Page == EFieldPage::Lens) { LeaveLens(); Show(EFieldPage::Home,HomeRow); }
    else if (Page==EFieldPage::Display && Calibration) { HDRDraft=OriginalHDR; Calibration=false; Show(Page); }
    else if (Page == EFieldPage::KeepDisplay) { FinishPreview(false); ReadVideo(); Show(EFieldPage::Display, ReturnRow); }
    else if (Page == EFieldPage::Performance && PerformanceReport)
    {
        PerformanceReport = false;
        Show(Page,6);
    }
    else if (Page == EFieldPage::Performance) Show(EFieldPage::Developer, Tool);
    else if (Page == EFieldPage::Tuning && TuningGroup >= 0)
    {
        const int32 Old = TuningGroup;
        TuningGroup = -1;
        Show(Page, Old);
    }
    else if (Page == EFieldPage::Tuning || Page == EFieldPage::Weather || Page == EFieldPage::Faces || Page == EFieldPage::Inspect)
        Show(EFieldPage::Developer, Tool);
    else if (Page == EFieldPage::Interface || Page == EFieldPage::Developer || Page == EFieldPage::Controls ||
             Page == EFieldPage::Graphics || Page == EFieldPage::Display || Page == EFieldPage::Audio ||
             Page == EFieldPage::Look || Page == EFieldPage::Camera || Page == EFieldPage::Glider) Show(EFieldPage::Settings, Category);
    else Show(EFieldPage::Home, HomeRow);
}

void SWayfinderMenu::Choose(int32 Index)
{
    if (Building || !Session->HUD.IsValid() || !Session->PC.IsValid() ||
        !Rows.IsValidIndex(Index) || !Rows[Index].Execute) return;
    if (Page==EFieldPage::Home && FParse::Param(FCommandLine::Get(),TEXT("unattended")))
        UE_LOG(LogTemp,Display,TEXT("WAYFINDER_SELECTED %s"),*Rows[Index].Label);
    WayfinderII::Cue(*Session,true);
    FocusRow(Index);
    // The callback can replace Rows or remove the menu from the player layer.
    const auto KeepAlive = SharedThis(this);
    if (Page == EFieldPage::Home) HomeRow = Index;
    if (Page == EFieldPage::Journal) JournalRow = Index;
    if (Page == EFieldPage::Developer) Tool = Index;
    if (Page == EFieldPage::Controls && !Capturing.IsValid())
    {
        // Listening temporarily reduces the list to a key and Cancel.
        if (BindingGroup.IsEmpty()) { GroupRow = Index; BindingRow = 0; }
        else BindingRow = Index;
    }
    auto Action = Rows[Index].Execute;
    Action();
}

void SWayfinderMenu::FocusRow(int32 Index)
{
    if (Building || !Rows.IsValidIndex(Index) || !Rows[Index].Execute || Focus == Index) return;
    const auto* HUD = Session->HUD.Get();
    if (!HUD) return;
    if (Focus!=INDEX_NONE) WayfinderII::Cue(*Session,false);
    Focus = Index;
    if (Page==EFieldPage::Valleys && WoodlandRow!=INDEX_NONE && Index>=WoodlandRow && Index<=WoodlandRow+3 && Session->Solo())
    {
        if (!WoodlandPreview) WoodlandPreview=Verdant::Wildwood::PrefetchTrees();
    }
    else WoodlandPreview.Reset();
    if (ChapterScroll && Highlights.IsValidIndex(Index)) ChapterScroll->ScrollDescendantIntoView(Highlights[Index],false);
    if (SettingsKeys)
    {
        const bool Overview=Page==EFieldPage::Settings;
        if (Overview && Index<Sections.Num()-1) Category=Index;
        FString Keys=TEXT("↑ ↓   Move");
        if (Overview && Index>=Sections.Num())
        {
            Keys+=Rows[Index].Change ? TEXT("      ← →   Adjust      Home / Y   Categories") : TEXT("      ←   Categories");
            if (Index!=QuickApply) Keys+=TEXT("      End / X   Go to Apply");
        }
        else
        {
            if (Overview && QuickApply!=INDEX_NONE) Keys+=TEXT("      →   Quick settings");
            else if (Rows[Index].Change) Keys+=TEXT("      ← →   Adjust");
            if (Page==EFieldPage::Camera && FWayfinderOptions::GazeTrial())
                Keys+=TEXT("      [  ]   Camera tab      PgUp / PgDn   Category");
            else if (Page==EFieldPage::Graphics) Keys+=TEXT("      [ ]  or  X / Y    Tab");
            else Keys+=TEXT("      PgUp / PgDn   or   LB / RB   Category");
        }
        SettingsKeys->SetText(FText::FromString(Keys+TEXT("      Enter / A   Select      Esc / B   Back")));
    }
    if (HasRowHints) ActionHint();
    for (int32 I = 0; I < Rows.Num(); ++I)
    {
        Markers[I]->SetText(I == Focus ? FText::FromString(TEXT("◆")) : FText::GetEmpty());
        Highlights[I]->SetBorderBackgroundColor(I == Focus ?
            FLinearColor(HUD->Brass.R, HUD->Brass.G, HUD->Brass.B, Page==EFieldPage::Valleys && I>0 && I<=9 ? 1.f : .15f) : FLinearColor::Transparent);
        if (Rows[I].Execute) {
            const bool Materials=Page==EFieldPage::FieldInventory||Page==EFieldPage::FieldCrafting;
            const auto Tint=[](int R,int G,int B){return FLinearColor::FromSRGBColor(FColor(R,G,B));};
            Names[I]->SetColorAndOpacity(Materials
                ? (ReadingOptions().HighContrast ? FLinearColor::White : I==Focus ? Tint(119,63,29) : Tint(55,37,23))
                : I==Focus ? HUD->Brass : ReadingOptions().HighContrast ? FLinearColor::White : HUD->Paper);
        }
    }
}

#if WITH_EDITOR
bool SWayfinderMenu::HasReviewFocus(int32 Index) const
{
    if (!HasKeyboardFocus() || Focus != Index || !Rows.IsValidIndex(Index) ||
        !Rows[Index].Execute || Markers.Num() != Rows.Num()) return false;
    for (int32 I = 0; I < Markers.Num(); ++I)
    {
        const bool Marked = Markers[I] && !Markers[I]->GetText().IsEmpty();
        if (Marked != (I == Index)) return false;
    }
    return true;
}
#endif

void SWayfinderMenu::Step(int32 Direction)
{
    for (int32 N = 1; N <= Rows.Num(); ++N)
    {
        const int32 I = ((Focus < 0 ? (Direction < 0 ? 0 : -1) : Focus) + N * Direction + Rows.Num()) % Rows.Num();
        if (Rows[I].Execute) { FocusRow(I); break; }
    }
}

void SWayfinderMenu::NavigateBack()
{
    if (Page==EFieldPage::GestureInput) Back();
    else if (Page==EFieldPage::Settings) SwitchSection(Sections.Num()-1);
    else if (InSettings() && !(Page==EFieldPage::Camera && GazePage) && HasChanges()) SwitchSection(INDEX_NONE);
    else Back();
}

FReply SWayfinderMenu::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
    const FKey Key = Event.GetKey();
    if (LiveFitting || ChartOpen || CompassOpen) return FReply::Unhandled();
    if (Page == EFieldPage::Frame)
    {
        FrameKey(Key,Event.IsRepeat());
        return FReply::Handled();
    }
    if (Capturing.IsValid())
    {
        if (!Event.IsRepeat()) CaptureBinding(Key);
        return FReply::Handled();
    }
    if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up || (Key == EKeys::Tab && Event.IsShiftDown())) Step(-1);
    else if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Tab) Step(1);
    else if (!Event.IsRepeat())
    {
        if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) Choose(Focus);
        else if (Key == EKeys::Escape || Key == EKeys::F10 || Key == EKeys::Gamepad_FaceButton_Right ||
                 Key == EKeys::Gamepad_Special_Right) NavigateBack();
    }
    return FReply::Handled();
}

FReply SWayfinderMenu::OnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent& Event)
{
    if (LiveFitting || ChartOpen || CompassOpen) return FReply::Unhandled();
    if (Event.GetKey() == EKeys::Gamepad_LeftY)
    {
        const float V = Event.GetAnalogValue();
        if (FMath::Abs(V) < .3f) StickHeld = false;
        if (!StickHeld && FMath::Abs(V) > .68f) { Step(V > 0 ? -1 : 1); StickHeld = true; }
    }
    return FReply::Handled();
}

FReply SWayfinderMenu::OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
    if (Capturing.IsValid())
    {
        CaptureBinding(Event.GetEffectingButton());
        return FReply::Handled();
    }
    if (LiveFitting || ChartOpen || CompassOpen) return FReply::Unhandled();
    if (Event.GetEffectingButton() == EKeys::RightMouseButton) NavigateBack();
    else if (Page == EFieldPage::Frame) FrameKey(Event.GetEffectingButton(),false);
    return FReply::Handled();
}
