#pragma once

#include "WayfinderHUD.h"
#include "Containers/Ticker.h"
#include "Hash/Blake3.h"
#include "WayfinderPreferences.h"
#include "FieldVideo.h"
#include "../CompassNative/DisplayPreviewPolicy.h"
#include "WayfinderII/GestureInput.h"
#include "WayfinderII/WorldPreview.h"
#include "Widgets/SCompoundWidget.h"
#include <atomic>

class FViewport;
class UWorld;

enum class EFieldPage : uint8
{
    Home, Journal, Settings, Together, Confirm, Working, Receipt, Notes, Write, Read,
    Interface, Audio, Graphics, Display, KeepDisplay, Controls, Developer, Weather, Faces, Inspect, Camera, Lens, Look, Frame, Tuning, Album, Print, Performance,
    Actions, Invite, Equipment, Wardrobe, OutfitName, Valleys, GestureInput, MaterialPractice, Glider, FieldInventory, FieldCrafting, Creation, CreationSeed
};

enum class EWayfinderVisit : uint8 { Save, New, Latest, Selected, Earlier, Cove, Birch, Bluff, Shelf, Sound, Gorge, Wildwood, Corrie, Ridge, Riverbank, WildwoodLantern };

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

namespace WayfinderII { class FTide; }
struct FMaterialPracticeState;
class SCompassManual;
namespace CompassNative { class FIslandCreation; }
class FWayfinderSession
{
public:
    // Install per local session. The factory returns a new private draft scope.
    TFunction<WayfinderII::FWorldActions()> WorldProvider;
    TSharedPtr<WayfinderII::FTide> Tide;
    WayfinderII::EGestureInput GestureInput=WayfinderII::EGestureInput::Protected;
    FString GestureFile;
    void LoadGestureInput();
    bool ApplyGestureInput(bool Press);
    bool PressToOpen() const { return GestureInput==WayfinderII::EGestureInput::Press; }
    TWeakObjectPtr<AWayfinderHUD> HUD;
    TSharedPtr<FMaterialPracticeState> MaterialPracticeState;
    TArray<uint64> FieldFiberSelection;
    TWeakObjectPtr<AHorizonController> PC;
    bool IsReady() const;
    bool Solo() const;
    AIsland* Island() const;
    FString SessionLabel() const;
    void Visit(EWayfinderVisit Operation, const FString& Slot,struct FWoodlandReturn* Draft=nullptr);
    TWeakObjectPtr<UWayfinderPreferences> Preferences;
    TWeakObjectPtr<class UWayfinderLens> Lens;
    TSharedPtr<class FWayfinderPerformance> Performance;
    bool OffersPerformance() const;
#if WITH_EDITOR
    bool ReviewPerformance(int32 Condition);
    TWeakPtr<SWayfinderMenu> ReviewViewer;
    uint32 ReviewPrintVersion=0;
#endif
    void MarkPerformance(bool Photo, bool Opening=false);
    void EndPerformance();
    bool FrontDoor = false;
    TSharedRef<std::atomic<bool>,ESPMode::ThreadSafe> Decoding=MakeShared<std::atomic<bool>,ESPMode::ThreadSafe>(false);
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
#if WITH_EDITOR
    bool HasReviewFocus(int32 Index) const;
    uint32 ReviewGeneration() const { return Generation; }
    TSharedPtr<SCompassManual> ReviewCompassPanel() const { return CompassOpen?CompassPanel:TSharedPtr<SCompassManual>{}; }
    FIntPoint ReviewDisplayPending() const { return PendingSize; }
    EWindowMode::Type ReviewDisplayMode() const { return PendingMode; }
    bool ReviewDisplayLease() const { return PreviewDisplay; }
    double ReviewDisplayEnds() const { return PreviewEnds; }
    CompassNative::DisplayPreview::Observation ReviewDisplayObservation() const { return ObserveDisplayPreview(); }
    const FString& ReviewPrintName() const { return SelectedPrint; }
    TFunction<void(SWayfinderMenu&)> ReviewBeforeUpload;
    FIntPoint ReviewUploadedSize=FIntPoint::ZeroValue;
    FString ReviewUploadedName;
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
    void ComposeLanding();
    void ComposeSpread(bool Valleys);
    int32 FieldBreak=INDEX_NONE,FieldFooter=INDEX_NONE;
    void ComposeJournal();
    int32 WaymarksBegin=INDEX_NONE;
    TSharedPtr<class SScrollBox> ChapterScroll;
    void RunVisit(EWayfinderVisit Operation, FString Slot = {});
    void OpenIslandCreation();
    void IslandCreationPage();
    void IslandSeedPage();
    void ConfirmIslandCreation();
    void LeaveIslandCreation();
    TSharedPtr<CompassNative::FIslandCreation> IslandDraft;
    FString CreationMessage,CreationSeed;
    int32 CreationStep=0,CreationSeedStep=0;
    int32 Offset = 0;
    EWayfinderVisit Travel = EWayfinderVisit::Latest;
    FTSTicker::FDelegateHandle RequestTimer;
    int32 WoodlandRow = INDEX_NONE;
    TSharedPtr<struct FStreamableHandle> WoodlandPreview;
    int32 HomeRow = 0;
    int32 GazePage = 0;
    int32 CameraRow = 0, ResponseRow = 0;
    FWayfinderOptions Draft;
    const FWayfinderOptions& ReadingOptions() const;
    TSharedPtr<struct FIdentityDraft> Fitting;
    FString OutfitName;
    TSharedRef<SWidget> WardrobeSample(int32 Row) const;
    void WardrobeEntry();
    void OfferFitting();
    bool LiveFitting=false;
    void OfferChart();
    bool ChartOpen=false;
    void WardrobePage();
    void WardrobeBack();
    void CloseWardrobe();
    void Settings();
    void OpenCompassManual(FString InitialCategory={});
    void ResumeCompassManual();
    void LeaveCompassManual();
    bool CompassOpen=false,CompassOwnerPage=false;
    EFieldPage CompassParent=EFieldPage::Home;
    int32 CompassParentRow=0;
    TSharedPtr<SCompassManual> CompassPanel;
    void Percent(FString Label, int32& Value, int32 Min=0, int32 Max=100);
    void FieldOfView();
    void Accessibility();
    void QuickSettings();
    void GestureSettings();
    bool PressDraft=false;
    int32 GestureRow=0;
    FString GestureError;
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
    void MaterialPractice();
    bool EnsureMaterialPractice();
    void GameplayMaterials();
    void ComposeGameplayMaterials();
    int32 GameplayTileStart=INDEX_NONE,GameplayTileEnd=INDEX_NONE,GameplayMaterialCategory=0,GameplayMaterialPage=0;
    EFieldPage MaterialHistoryReturn=EFieldPage::Developer;
    uint64 GameplayInspectedFiber=0;
    FString GameplaySummary,GameplaySelection;
    bool GameplayOpening=false;
    int32 PracticeJournalIndex=0;
    FString DeliveryReceiptSelection;
    int32 DeliveryHistoryPage=0;
    int32 GliderSmoothingDraft=65;
    int32 MaterialBrowseOrder=0;
    bool MaterialAvailableOnly=false;
    bool MaterialBrowseOpen=false;
    int32 MaterialBrowsePage=0;
    bool MaterialTraceOpen=false;
    bool MaterialCatalogOpen=false;
    int32 MaterialCatalogType=0,MaterialCatalogState=0,MaterialCatalogPage=0;
    uint64 MaterialCatalogSource=0,MaterialCatalogItem=0,MaterialCatalogEvent=0;
    uint64 MaterialCatalogRootItem=0,MaterialCatalogRootEvent=0;
    bool MaterialFiberOpen=false;
    TArray<uint64> MaterialFiberPick;
    uint64 MaterialTraceItem=0;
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
    FieldVideo::FQuality VideoDraft;
    FieldVideo::FPanel Screen;
    FieldVideo::FOutput OriginalHDR, HDRDraft;
    bool Calibration=false, PreviewHDR=false;
    Scalability::FQualityLevels OriginalLevels;
    Scalability::FQualityLevels Levels;
    FIntPoint CurrentSize, PendingSize;
    EWindowMode::Type CurrentMode = EWindowMode::Windowed;
    EWindowMode::Type PendingMode = EWindowMode::Windowed;
    bool PendingSync = false;
    float PendingCap = 0.f;
    bool PreviewDisplay = false, PreviewReady=false;
    double PreviewEnds = 0.;
    TWeakObjectPtr<UWorld> PreviewWorld;
    FViewport* PreviewSurface=nullptr; // compare identity only; resolve actual current viewport before readback
    FString PreviewMonitorKey;
    CompassNative::DisplayPreview::Observation ObserveDisplayPreview() const;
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
    int32 JournalRow=0;
    TSharedPtr<SWidget> Folio;
    void ComposeEditor(const TSharedRef<class SVerticalBox>& Book);
    void SaveNote();
    void Album();
    TSharedPtr<struct FWayfinderArchive> Archive;
    FString PrintStatus;
    int32 AlbumFilter=0;
    bool ScanPhotographs=true;
    void ReadPrintInfo(const FBlake3Hash& Hash,const TArray<uint8>& Packed);
    void ExportPrint();
    void LoadPrint(int32 Preferred=0);
    FDateTime PrintModified;
    bool OpeningPrint=false;
    void ContactSheet(TArray<FString> Leaves);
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
    bool CommitVisit(float,TSharedPtr<struct FStreamableHandle> Forest,TSharedPtr<FWoodlandReturn> TerrainTicket);
    FString Destination;
    TArray<TSharedPtr<class SBorder>> Highlights;
    TArray<TSharedPtr<class STextBlock>> Markers;
    TArray<TSharedPtr<class STextBlock>> Names;
};
