#pragma once

#include "WayfinderHUD.h"
#include "WayfinderPreferences.h"
#include "Widgets/SCompoundWidget.h"

enum class EFieldPage : uint8 { Home, Journal, Settings, Together, Confirm, Working, Receipt, Notes, Write, Read };

enum class EWayfinderVisit : uint8 { Save, New, Latest, Selected, Earlier };

struct FFieldRow
{
    FString Label;
    FString Value;
    TFunction<void()> Execute;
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
