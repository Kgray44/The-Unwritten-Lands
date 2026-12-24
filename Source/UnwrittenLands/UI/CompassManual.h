#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "InputCoreTypes.h"
#include "../Compass/Registry.h"

class SScrollBox;
class SVerticalBox;
class SEditableTextBox;
class STextBlock;
class FWayfinderSession;

// UI only: the owner-backed session is the sole source of values/drafts.
// This snapshot deliberately cannot perform a native write.
struct FCompassFieldValue
{
    TOptional<Compass::Value> Requested,Effective,Pending;
    FString Source,Restriction,Help;
    bool Available=false,Modified=false,Pinned=false,Protected=false,HasInherited=false;
};
struct FCompassBindingView { bool Ready=false,NoChange=false;FString Message,Summary; };
struct FCompassPendingGroup { Compass::Timing Activation;Compass::Authority Permission;TArray<FString> Ids; };
struct FCompassPresetChoice { FString Key,Label,Detail;bool Custom=false; };
struct FCompassPresetTransfer { bool Ready=false;FString Message;TArray<FString> Rows; };
struct FCompassPresetRow { FString Id,Label,Before,After,Reason;bool Eligible=false; };
struct FCompassProfileTransfer { bool Ready=false;FString Message;TArray<FCompassPresetRow> Fields;TArray<FString> Notices; };
struct FCompassManualServices
{
    const Compass::Registry* Registry=nullptr;
    TFunction<FCompassFieldValue(const Compass::Id&)> Read;
    TFunction<std::vector<Compass::SearchHit>(const FString&)> Search;
    TFunction<void(Compass::Depth)> SetDepth;
    Compass::Depth InitialDepth=Compass::Depth::Simple;
    TFunction<Compass::Result(const Compass::Id&,Compass::Value)> Edit;
    TFunction<FCompassBindingView(const Compass::Id&,FKey)> ReviewBinding;
    TFunction<Compass::Result()> StageBinding;
    TFunction<void()> CancelBinding;
    TFunction<Compass::Result(const Compass::Id&)> Reset,ResetInherited,TogglePin,ToggleProtect;
    TFunction<Compass::Result()> Apply,Undo,Redo,Discard,RestoreRealistic;
    TFunction<Compass::Result(const Compass::Id&,bool)> Compare;
    TFunction<bool()> CompareActive;
    TFunction<int32()> PendingCount;
    TFunction<TArray<FCompassPendingGroup>()> PendingGroups;
    TFunction<Compass::Result(const TArray<FString>&)> ApplyGroup;
    TFunction<TArray<FString>()> Pins,Recent,History;
    TFunction<Compass::Result()> ClearLocalHistory;
    TFunction<void(const FString&)> RememberSearch;
    TFunction<TArray<FString>(const FString&)> Inspect;
    TFunction<TArray<FCompassPresetChoice>()> PresetLabels,CaptureSources;
    TFunction<TArray<FCompassPresetRow>(const FString&,bool)> CaptureFields;
    TFunction<Compass::Result(const FString&,const FString&,bool,const TArray<FString>&)> SavePreset;
    TFunction<Compass::Result(const FString&,const FString&,bool)> RenameDuplicatePreset;
    TFunction<Compass::Result(const FString&)> RetirePreset;
    TFunction<FCompassPresetTransfer(const FString&)> ReviewImport;
    TFunction<Compass::Result(const FString&)> ConfirmImport;
    TFunction<FString(const FString&)> ExportPreset;
    TFunction<FString()> PresetNotice;
    TFunction<TArray<FCompassPresetChoice>()> ProfileChoices;
    TFunction<TArray<FCompassPresetRow>(bool)> ProfileCaptureFields;
    TFunction<Compass::Result(const FString&,bool,const TArray<FString>&)> SaveProfileSnapshot;
    TFunction<Compass::Result(const FString&,const FString&,bool)> RenameDuplicateProfile;
    TFunction<TArray<FCompassPresetRow>(const FString&,const FString&)> CompareProfiles;
    TFunction<Compass::Result(const FString&,const TArray<FString>&)> StageProfileFields;
    TFunction<Compass::Result(const FString&,const TArray<FString>&)> ApplyProfileFields;
    TFunction<TArray<FCompassPresetRow>(const FString&)> ReviewProfileExport;
    TFunction<Compass::Result(const FString&,const TArray<FString>&,FString&)> ExportProfile;
    TFunction<FCompassProfileTransfer(const FString&)> ReviewProfileImport;
    TFunction<Compass::Result(const FString&,const FString&,const TArray<FString>&)> ConfirmProfileImport;
    TFunction<FString()> ProfileNotice;
    TFunction<TArray<FString>()> PinGroupNames;
    TFunction<TArray<FString>(const FString&)> PinGroupFields;
    TFunction<Compass::Result(const FString&,const FString&)> SaveCategoryPins;
    TFunction<Compass::Result(const FString&)> RemovePinGroup;
    TFunction<Compass::Result(const Compass::Id&,int32)> MovePin;
    TFunction<TArray<FCompassPresetChoice>()> RestoreChoices;
    TFunction<TArray<FCompassPresetRow>(const FString&,bool)> PreviewRestore;
    TFunction<Compass::Result(const FString&,bool,const TArray<FString>&)> StageRestore;
    TFunction<TArray<FCompassPresetRow>(const FString&,bool)> PreviewPreset;
    TFunction<Compass::Result(const FString&,bool,const TArray<FString>&)> StagePreset;

    TFunction<void(const Compass::Id&)> Visit;
    TFunction<void(const FString&)> OpenOwnerPage;
    TFunction<void()> Close;
};

class SCompassManual final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCompassManual){}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FCompassManualServices> InServices,
                   const FWayfinderSession& Session,FString InitialCategory={});
    ~SCompassManual();
    void ResumeFromOwner();
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
    FReply OnPreviewMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    FReply OnKeyDown(const FGeometry&,const FKeyEvent&) override;
    FReply OnKeyUp(const FGeometry&,const FKeyEvent&) override;
    FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent&) override;
    void OnFocusLost(const FFocusEvent&) override;
    void Tick(const FGeometry&,double,float) override;
private:
    friend class AWayfinderHUD; // native qualification uses read-only visual state.
    enum class EFilter : uint8 { Category, Pinned, Recent, Modified, Pending };
    struct FVisible { Compass::Id Id; FString SearchReason; bool Deeper=false; };
    TSharedPtr<FCompassManualServices> Services;
    TSharedPtr<SVerticalBox> Index,Rows,Notes,Root,Header;
    TSharedPtr<SScrollBox> BodyScroll,NotesScroll;
    TSharedPtr<SEditableTextBox> SearchBox;
    TMap<FString,TSharedPtr<SWidget>> RowWidgets;
    TArray<FString> Categories;
    TArray<FVisible> Visible;
    std::map<Compass::Id,FCompassFieldValue> Cache;
    TMap<FString,float> ScrollByCategory;
    TOptional<Compass::Id> Selected,CompareId,RevealId;
    TOptional<Compass::Id> CaptureId,SliderDragId;
    TOptional<Compass::Value> SliderDragValue;
    FString Category,Search,Status,OwnerTarget,ActivePinGroup,LastInkHeading;
    TOptional<Compass::Id> LastNotesArt;
    Compass::Depth Depth=Compass::Depth::Simple;
    EFilter Filter=EFilter::Category;
    int32 ActiveCategory=0;
    bool Compact=false,MeasuredLayout=false,Technical=false,ExitPending=false,PaperOpened=false,RebuildingPresentation=false;
    bool NotesExpanded=false,CompareKey=false,AnalogX=false,AnalogY=false;
    bool ReduceMotion=false,HighContrast=false,Solo=false,FrontDoor=false,CanSurvey=false,CanCreateIsland=false,CanFieldPerformance=false;
    FString WorldRuleStatus;
    bool SearchEditing=false;
    TOptional<Compass::Id> BindingCaptureId;
    bool BindingListening=false;
    double BindingDeadline=0.;
    FCompassBindingView BindingReview;
    float TextScale=1.f;
    FLinearColor Paper,PaperShade,Ink,Muted,Pine,Brass,Warning;
    FVector2D LastSize=FVector2D::ZeroVector;
    void Build();
    void SetPalette();
    bool RefreshPresentation();
    void RefreshVisible(bool RestoreScroll=true);
    void RefreshValues();
    void BuildIndex();
    void BuildRows();
    void BuildNotes();
    void SelectCategory(FString InCategory);
    void Select(const Compass::Id&,bool Scroll=false);
    void MoveRow(int32 Direction);
    void MoveCategory(int32 Direction);
    void Adjust(int32 Direction,bool Coarse=false);
    void SetValue(const Compass::Id&,Compass::Value);
    void EnterNumeric(const Compass::Id&,const FText&,ETextCommit::Type);
    void OnSearchChanged(const FText&);
    void SetDepth(Compass::Depth);
    void SetFilter(EFilter);
    void Run(TFunction<Compass::Result()>& Action,const FString& Success);
    void RequestBack();
    void ConfirmExit(bool Apply);
    void OpenOwner(FString Name);
    void BeginBindingCapture(const Compass::Id&);
    void CaptureBindingKey(FKey);
    void CancelBindingCapture(bool RestoreFocus=true);
    void StageCapturedBinding();
    void BeginCompare();
    void EndCompare();
    void SetStatus(FString Message);
    int32 Pending() const;
    const Compass::Definition* Definition(const Compass::Id&) const;
    const FCompassFieldValue& Value(const Compass::Id&) const;
    TOptional<Compass::Value> Shown(const Compass::Id&) const;
    TSharedRef<SWidget> Row(const FVisible& Entry);
    TSharedRef<SWidget> Control(const Compass::Definition&);
    TSharedRef<SWidget> Action(FString Label,TFunction<void()> Callback,bool Primary=false,bool Enabled=true);
    TSharedRef<SWidget> Label(FString Text,int32 Size=13,FLinearColor Color=FLinearColor::Transparent,bool Bold=false) const;
    TSharedRef<SWidget> Rule() const;
    FText ValueText(const Compass::Id&) const;
    FText FieldState(const Compass::Id&) const;
    bool IsInstrumentView() const;
    bool HasFocusedTextEditor() const;
    void FocusManual();
};

// The native factory binds this presentation to existing owner-backed settings.
TSharedRef<FCompassManualServices> CreateCompassManualServices(TSharedRef<FWayfinderSession> Session,bool DeveloperPage=false);
