#pragma once

#include "WayfinderHUD.h"
#include "Containers/Ticker.h"
#include "WayfinderPreferences.h"
#include "Widgets/SCompoundWidget.h"
#include <atomic>
// Core can adopt the notebook and album before installing the survey.
// Require the exact reverse lookup, not just an older trail format.
#if __has_include("../Exploration/Trail.h") && __has_include("../Exploration/ExplorerJourney.h")
#include "../Exploration/Trail.h"
#endif
#if defined(JOURNEY_PRINT_PLACE) && __has_include("../Exploration/ExplorerJourney.h")
#define WAYFINDER_HAS_JOURNEY 1
#else
#define WAYFINDER_HAS_JOURNEY 0
#endif

enum class EFieldPage : uint8
{
    Home, Journal, Settings, Together, Confirm, Working, Receipt, Notes, Write, Read,
    Interface, Audio, Graphics, Display, KeepDisplay, Controls, Developer, Weather, Faces, Inspect, Camera, Lens, Look, Frame, Tuning, Album, Print, Performance,
    Actions, Invite, Equipment, Survey, Instruments, SurveyNote, Shore, PlacePhoto
};

enum class EWayfinderVisit : uint8 { Save, New, Latest, Selected, Earlier };

// A filtered collection and the rows currently visible in the book.
struct FJournalPages
{
    int32 Count=0, Capacity=1, First=0, FirstRow=0;
    constexpr int32 Last() const { return Count>0 ? (Count-1)/Capacity : 0; }
    constexpr int32 Current() const { return First/Capacity; }
    constexpr int32 Visible(int32 Number) const
    {
        const int32 Left=Count-Number*Capacity;
        return Left<Capacity ? Left : Capacity;
    }
    constexpr int32 MatchRow(int32 Number,int32 Row) const
    {
        const int32 Slot=Row>=FirstRow && Row<FirstRow+Visible(Current()) ? Row-FirstRow : 0;
        return FirstRow+(Slot<Visible(Number) ? Slot : Visible(Number)-1);
    }
};

struct FFieldRow
{
    FString Label;
    FString Value;
    TFunction<void()> Execute;
    TFunction<void(int32)> Change;
    FString Hint;
    TFunction<FText()> Check;
    bool RequiresConsent=false;
    // Percentage rows share one draft between the slider and the keys.
    int32* Percent=nullptr;
    int32 MinPercent=0, MaxPercent=100;
};

class FWayfinderSession
{
public:
    TWeakObjectPtr<AWayfinderHUD> HUD;
    TWeakObjectPtr<AHorizonController> PC;
    bool IsReady() const;
    bool Solo() const;
    AIsland* Island() const;
    FString SessionLabel() const;
    void Visit(EWayfinderVisit Operation, const FString& Slot);
    TWeakObjectPtr<UWayfinderPreferences> Preferences;
    TWeakObjectPtr<class UWayfinderLens> Lens;
    bool ReadingFrame=false;
    TFunction<void()> NextPlacePhoto;
    void ReleaseFrame()
    {
        ReadingFrame=false;
        auto Next=MoveTemp(NextPlacePhoto);
        NextPlacePhoto=nullptr;
        if (Next) Next();
    }
    TSharedPtr<class FWayfinderPerformance> Performance;
    bool OffersPerformance() const;
#if WITH_EDITOR
    bool ReviewPerformance(int32 Condition);
#endif
    void MarkPerformance(bool Photo, bool Opening=false);
    void EndPerformance();
    bool FrontDoor = false;
    TMap<FString,float> TuningDefaults;
    TOptional<FVector2D> OriginalWind;
    struct FInk { FLinearColor Sea, Paper, Brass; float Fade; };
    TOptional<FInk> OriginalInk;
};

class SWayfinderMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SWayfinderMenu) {}
    SLATE_END_ARGS()
    void Construct(const FArguments& Args, TSharedRef<FWayfinderSession> InSession, bool Direct);
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnKeyDown(const FGeometry& Layout, const FKeyEvent& Event) override;
    FReply OnPreviewKeyDown(const FGeometry& Layout, const FKeyEvent& Event) override;
    FReply OnMouseButtonDown(const FGeometry& Layout, const FPointerEvent& Event) override;
    FReply OnAnalogValueChanged(const FGeometry& Layout, const FAnalogInputEvent& Event) override;
    void Show(EFieldPage Next, int32 Preferred = 0);
    void Back();
    void Choose(int32 Index);
    void Step(int32 Direction);
    void FocusRow(int32 Index);
    bool ReadingFiles() const { return ReadCancel.IsValid(); }
    const FString& LatestEntry() const { return Latest; }
    FText BookKeys() const;
#if WITH_EDITOR
    bool HasReviewFocus(int32 Index) const;
#if WAYFINDER_HAS_JOURNEY
    bool ReviewAtlasIdentity();
    bool ReviewInstruments() const;
    FVector2D ReviewChartCentre() const { return Centre; }
    bool ReviewAtlasPrint() const;
#endif
    bool ReviewNotePage(const FString& Expected) const;
    const FJournalPages& ReviewPages() const { return Browsing; }
    bool WaitingForProof() const { return ProofStop.IsValid(); }
    bool ShowingProof(int32 Row) const;
#endif
    EFieldPage Page = EFieldPage::Home;
    int32 Focus = INDEX_NONE;
    TArray<FFieldRow> Rows;
    TSharedPtr<FWayfinderSession> Session;
private:
    FString Title, Detail, Kicker;
    FString Question, Accept, Receipt;
    EFieldPage ReturnTo = EFieldPage::Home;
    int32 ReturnRow = 0;
    TFunction<void()> Pending;
    bool StickHeld = false;
    bool Building = false;
    uint32 Generation = 0;
    void Add(FString Label, TFunction<void()> Action, FString Value = {});
    void Choice(FString Label, TFunction<void(int32)> Change, FString Value);
    template<typename T> static T Cycle(const TArray<T>& List, const T& Now, int32 Direction)
    {
        const int32 I = List.IndexOfByKey(Now);
        if (I == INDEX_NONE) return Direction < 0 ? List.Last() : List[0];
        return List[(I + Direction + List.Num()) % List.Num()];
    }
    void Ask(FString Prompt, FString Yes, TFunction<void()> Action);
    void BuildPage();
    void OfferActions();
    void BeginActions();
    void ActionsPage();
    void ActionHint();
    bool HasRowHints = false;
    void ActionResult(bool Sent);
    EActiveTimerReturnType RefreshAction(double, float, uint32 Revision);
    bool DirectActions = false;
    EFieldPage ActionParent = EFieldPage::Home;
    int32 ParentRow = 0, ActionRow = 0;
    FGuid ActionTicket;
    uint8 ActionGesture = 0;
    TWeakObjectPtr<ACharacter> ActionPartner, Companion;
    void Compose();
    void RunVisit(EWayfinderVisit Operation, FString Slot = {});
    int32 Offset = 0;
    EWayfinderVisit Travel = EWayfinderVisit::Latest;
    FTSTicker::FDelegateHandle RequestTimer;
    int32 HomeRow = 0;
    int32 GazePage = 0;
    int32 CameraRow = 0, ResponseRow = 0;
    FWayfinderOptions Draft;
    const FWayfinderOptions& ReadingOptions() const;
    void Settings();
    void Percent(FString Label, int32& Value, int32 Min=0, int32 Max=100);
    void FieldOfView();
    void Accessibility();
    void QuickSettings();
    bool InSettings() const;
    bool HasChanges() const;
    void SwitchSection(int32 Section);
    void MoveSection(int32 Direction);
    void NavigateBack();
    void ChangeCameraPage(int32 Target);
    template<typename T=FreeGaze::FCameraOptions>
    static constexpr int32 CameraTabCount() { return requires(T Item){ Item.RunPercent; } ? 5 : 4; }
    void LeaveSettings(TFunction<void()> Leave);
    TArray<FFieldRow> Sections;
    int32 SectionForPage() const;
    bool Discarding=false;
    TSharedPtr<class STextBlock> ChangeStatus;
    TSharedPtr<class STextBlock> SettingsKeys;
    void ComposeSettings();
    void OptionsPage();
    void Keybinds();
    void CaptureBinding(FKey Physical);
    FString BindingGroup, BindingNote;
    FKey Capturing;
    int32 GroupRow = 0;
    int32 BindingRow = 0;
    void LensPage();
    void LeaveLens();
    void FrameKey(FKey Key, bool Repeat);
    bool Thirds = true;
    void Tuning();
    int32 TuningGroup = -1;
    bool CheckShot(float);
    FString ShotPath, PhotoRecord;
    FTSTicker::FDelegateHandle PhotoTimer;
    double ShotTime = 0.;
    void Developer();
    void Inspect();
    void PerformancePage();
    bool PerformanceReport = false;
    void UpdateReadout();
    EActiveTimerReturnType RefreshReadout(double, float, uint32 Revision);
    TArray<TSharedPtr<class STextBlock>> MeterWidgets;
    int32 PropertyPage = 0;
    FString Feedback;
    void Reopen(FString Message);
    int32 Category = 0;
    int32 QuickApply = INDEX_NONE;
    int32 Tool = 0;
    int32 QualityPage = 0;
    Scalability::FQualityLevels OriginalLevels;
    Scalability::FQualityLevels Levels;
    FIntPoint CurrentSize, PendingSize;
    EWindowMode::Type CurrentMode = EWindowMode::Windowed;
    EWindowMode::Type PendingMode = EWindowMode::Windowed;
    bool PendingSync = false;
    float PendingCap = 0.f;
    bool PreviewDisplay = false;
    double PreviewEnds = 0.;
    void Video();
    void Graphics();
    void FinishPreview(bool Keep);
    void Preview();
    void ReadVideo();
    bool RevertTimer(float);
    TSharedPtr<class STextBlock> Description;
    FTSTicker::FDelegateHandle Countdown;
public:
    void Cleanup();
private:
    void Notes();
    FJournalPages Browsing;
    bool BrowseKey(FKey Key,bool Repeat);
    void TurnPage(int32 Number,int32 TargetRow);
    FText BrowseLabel(int32 Number) const;
    void ReadNotes();
    void CancelRead();
    TSharedPtr<std::atomic<bool>,ESPMode::ThreadSafe> ReadCancel;
    TArray<FString> NoteFiles;
    TArray<int32> Sightings, Conditions;
    enum class ENotebook : uint8 { All, Wildlife, Weather };
    ENotebook Notebook=ENotebook::All;
    void OfferObservation();
    // Transient target identity for safe return from a note. Never serialized.
    TOptional<uint32> ObservedSubject;
    FGuid ObservedWorld;
    TWeakObjectPtr<APawn> ObservedBy;
    FString Latest;
    bool NotesReady=false, LimitedNotes=false;
    void Journal();
    void NotePage(const FString& Section,const FString& Heading,const FString& Body,FDateTime When,bool IsPlace);
    FDateTime NoteModified;
    FString NoteHeading;
#if WITH_EDITOR
    TWeakPtr<class STextBlock> ReviewBody;
#endif
    void Survey();
    bool ChartKey(FKey Key,bool Stick=false);
    void OfferSurvey();
    void OpenSurvey(bool FromPhoto=false,int32 PhotoEntry=INDEX_NONE);
    void OfferPhotoMap();
    bool SaveObservation(const FString& Text);
    int32 SurveyRow=0, ChartZoom=1;
    bool ChartXHeld=false, ChartYHeld=false;
    FVector2D Centre=FVector2D::ZeroVector;
    TOptional<FVector> PhotoPoint;
#if WAYFINDER_HAS_JOURNEY
    Journey::FRegion SurveyRegion;
    TSharedPtr<class STextBlock> ShoreStatus;
#endif
    TSharedPtr<struct FChartIndex> ChartIndex;
    FGuid EditingPlace;
    int32 SurveyNote=0, MapRow=0, InstrumentRow=0;
    int32 PlaceImage=0;
    FGuid ImagePlace;
    FString ImageCaption;
    void ViewPlacePhoto(int32 Entry,FGuid Place);
    bool Naming=false, FromPhotograph=false, PhotoOnly=false;
    FString SurveyStatus;
    int32 JournalRow=0;
    TSharedPtr<SWidget> Folio;
    void ComposeEditor(const TSharedRef<class SVerticalBox>& Book);
    void SaveNote();
    void Album();
    void ReturnToAlbum();
    void FocusPhotograph();
    TSharedPtr<class SBox> ProofPage;
    TSharedPtr<std::atomic<bool>,ESPMode::ThreadSafe> ProofStop;
#if WITH_EDITOR
    FString PreviewLeaf;
#endif
    TSharedPtr<struct FWayfinderArchive> Archive;
    FString PrintStatus;
    int32 AlbumFilter=0;
    bool ScanPhotographs=true;
    void ReadPrintInfo(TConstArrayView<uint8> Bytes);
    void ExportPrint();
    void LoadPrint();
    FString SelectedPrint, PrintSize;
    TSharedPtr<SWidget> PrintImage;
    int32 PrintOffset = 0;
    int32 AlbumRow = 0;
    void FocusMenu();
    int32 NotesOffset = 0;
    int32 NoteRow = 0;
    EFieldPage NoteFrom = EFieldPage::Notes;
    int32 DraftRow = 0;
    FString DraftNote, CurrentNote, NoteError;
    TSharedPtr<class SMultiLineEditableText> Editor;
    FString SaveError;
    FString Applied;
    void SavedSettings();
    EActiveTimerReturnType Reveal(double, float);
    double Opened = 0.;
    void Result(FString Text);
    bool CommitVisit(float);
    FString Destination;
    TArray<TSharedPtr<class SBorder>> Highlights;
    TArray<TSharedPtr<class STextBlock>> Markers;
    TArray<TSharedPtr<class STextBlock>> Names;
};
