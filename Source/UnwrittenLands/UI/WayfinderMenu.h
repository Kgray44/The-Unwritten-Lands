#pragma once

#include "WayfinderHUD.h"
#include "WayfinderPreferences.h"
#include "Widgets/SCompoundWidget.h"

enum class EFieldPage : uint8
{
    Home, Journal, Settings, Together, Confirm, Working, Receipt, Notes, Write, Read,
    Interface, Audio, Graphics, Display, KeepDisplay, Controls, Developer, Weather, Faces, Inspect, Camera, Lens
};

enum class EWayfinderVisit : uint8 { Save, New, Latest, Selected, Earlier };

struct FFieldRow
{
    FString Label;
    FString Value;
    TFunction<void()> Execute;
    TFunction<void(int32)> Change;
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
    bool FrontDoor = false;
};

class SWayfinderMenu : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SWayfinderMenu) {}
    SLATE_END_ARGS()
    void Construct(const FArguments& Args, TSharedRef<FWayfinderSession> InSession);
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
    void Compose();
    void RunVisit(EWayfinderVisit Operation, FString Slot = {});
    int32 Offset = 0;
    EWayfinderVisit Travel = EWayfinderVisit::Latest;
    TWeakPtr<FActiveTimerHandle> RequestTimer;
    int32 HomeRow = 0;
    FWayfinderOptions Draft;
    void Settings();
    void OptionsPage();
    void LensPage();
    void LeaveLens();
    EActiveTimerReturnType CheckShot(double, float);
    FString ShotPath, PhotoRecord;
    double ShotTime = 0.;
    void Developer();
    void Inspect();
    int32 PropertyOffset = 0;
    FString Feedback;
    void Reopen(FString Message);
    int32 Category = 0;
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
    EActiveTimerReturnType RevertTimer(double, float);
    TSharedPtr<class STextBlock> Description;
    TWeakPtr<FActiveTimerHandle> Countdown;
public:
    void Cleanup();
private:
    void Notes();
    void ComposeEditor(const TSharedRef<class SVerticalBox>& Book);
    void SaveNote();
    void FocusMenu();
    int32 NotesOffset = 0;
    FString DraftNote, CurrentNote, NoteError;
    TSharedPtr<class SEditableTextBox> Editor;
    FString SaveError;
    EActiveTimerReturnType Reveal(double, float);
    double Opened = 0.;
    void Result(FString Text);
    EActiveTimerReturnType CommitVisit(double, float);
    FString Destination;
    TArray<TSharedPtr<class SBorder>> Highlights;
    TArray<TSharedPtr<class STextBlock>> Markers;
    TArray<TSharedPtr<class STextBlock>> Names;
};
