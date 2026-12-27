#pragma once
#include "FieldStack.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"

// Wayfinder supplies its existing SFieldMaterialIcon, reading settings and
// permitted place names. It owns input mappings and the pending operation.
// This widget inspects a snapshot and returns intent only, never inventory.
class SQuartermasterTwigCard final : public SCompoundWidget
{
    using FCard=Quartermaster::FieldCard;
    using FRow=Quartermaster::FieldRow;
    using FRef=Quartermaster::ItemRef;
    using FChoice=Quartermaster::FieldChoice;
    using FEntry=TSharedPtr<FRow>;
    using FList=SListView<FEntry>;
public:
    using FPick=TFunction<void(const FCard&,FChoice,FRef)>;
    using FMark=TFunction<void(const FCard&,FRef,bool)>;
    using FPermission=TFunction<bool(FRef)>;
    using FOrigin=TFunction<FText(const FRow&)>;
    SLATE_BEGIN_ARGS(SQuartermasterTwigCard) : _ListHeight(260.f) {}
        SLATE_DEFAULT_SLOT(FArguments, Illustration)
        SLATE_ATTRIBUTE(FSlateFontInfo, ReadingFont)
        SLATE_ATTRIBUTE(FOptionalSize, ListHeight)
        SLATE_EVENT(FSimpleDelegate, OnEmptyFocus)
        SLATE_ARGUMENT(FPick, Pick)
        SLATE_ARGUMENT(FMark, Mark)
        SLATE_ARGUMENT(FPermission, MayMark)
        SLATE_ARGUMENT(FOrigin, Origin)
    SLATE_END_ARGS()

    void Construct(const FArguments& A)
    {
        Font=A._ReadingFont;
        OnEmptyFocus=A._OnEmptyFocus;
        OnPick=A._Pick; OnMark=A._Mark; MayMark=A._MayMark; Origin=A._Origin;
        ChildSlot
        [
            SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[A._Illustration.Widget]
            +SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SAssignNew(Toggle,SButton).OnClicked(this,&SQuartermasterTwigCard::ToggleList)
                [SAssignNew(Title,STextBlock).Font(Font).AutoWrapText(true)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(4,0,4,6)
            [SAssignNew(Summary,STextBlock).Font(Font).AutoWrapText(true)]
            +SVerticalBox::Slot().AutoHeight()
            [
                SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,4))
                +SWrapBox::Slot()[Action(Quick,NSLOCTEXT("Quartermaster","Quick","Choose one"),FChoice::Quick)]
                +SWrapBox::Slot()[Action(Random,NSLOCTEXT("Quartermaster","Draw","Random twig"),FChoice::Random)]
            ]
            +SVerticalBox::Slot().AutoHeight().Padding(0,6)
            [
                SAssignNew(Inspection,SVerticalBox).Visibility(EVisibility::Collapsed)
                +SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SBox).HeightOverride(A._ListHeight)
                    [
                        SAssignNew(List,FList).ListItemsSource(&Entries)
                        .SelectionMode(ESelectionMode::Single).ClearSelectionOnClick(false)
                        .EnableAnimatedScrolling(false)
                        .OnGenerateRow(this,&SQuartermasterTwigCard::MakeEntry)
                        .OnSelectionChanged(this,&SQuartermasterTwigCard::Inspect)
                    ]
                ]
                +SVerticalBox::Slot().AutoHeight().Padding(4,6)
                [SAssignNew(Details,STextBlock).Font(Font).AutoWrapText(true)]
                +SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,4))
                    +SWrapBox::Slot()[Action(Exact,NSLOCTEXT("Quartermaster","Use","Choose this twig"),FChoice::Exact)]
                    +SWrapBox::Slot()
                    [
                        SAssignNew(Favorite,SButton).OnClicked(this,&SQuartermasterTwigCard::MarkFocused)
                        [SAssignNew(Keep,STextBlock).Font(Font).AutoWrapText(true)]
                    ]
                    +SWrapBox::Slot()
                    [
                        SNew(SButton).OnClicked(this,&SQuartermasterTwigCard::Fold)
                        [SNew(STextBlock).Font(Font).Text(NSLOCTEXT("Quartermaster","Fold","Back to stack"))]
                    ]
                ]
            ]
        ];
        Refresh({},{});
    }

    // Refresh when stock, visibility or the survey changes. Bind font and
    // height to the owner's reading settings for in-place text adjustments.
    void Refresh(FCard Next,FRef Selected)
    {
        const bool HadFocus=HasFocusedDescendants();
        Card=MoveTemp(Next);
        if (!Card.Summary.Valid || Card.Rows.size()!=Card.Summary.Total) Card={};
        const bool NewGroup=Cursor.Group!=Card.Group;
        Cursor.Refresh(Card,1);
        Cursor.Selected=Selected;
        if (NewGroup && Quartermaster::ValidRef(Selected)) Cursor.Focus=Selected;
        Cursor.Refresh(Card,1);
        Entries.Reset();
        for (const auto& Row : Card.Rows) Entries.Add(MakeShared<FRow>(Row));
        List->ClearSelection();
        List->RequestListRefresh();
        const auto& S=Card.Summary;
        Title->SetText(S.Valid ? FText::Format(NSLOCTEXT("Quartermaster","Twigs","Twigs ×{0}"),Number(S.Total))
                               : NSLOCTEXT("Quartermaster","Hidden","Twigs"));
        Summary->SetText(S.Valid ? FText::Format(NSLOCTEXT("Quartermaster","Counts",
            "{0} available · {1} protected · {2} reserved"),Number(S.Available),Number(S.Protected),Number(S.Reserved))
            : NSLOCTEXT("Quartermaster","Unavailable","Stock unavailable"));
        Toggle->SetEnabled(!Entries.IsEmpty());
        Quick->SetEnabled(OnPick && S.Available>0);
        Random->SetEnabled(OnPick && S.Available>0);
        Inspection->SetVisibility(Cursor.Expanded ? EVisibility::Visible : EVisibility::Collapsed);
        if (Cursor.Expanded) Reveal();
        if (HadFocus && Entries.IsEmpty()) OnEmptyFocus.ExecuteIfBound();
    }

    // The menu can route its remapped Back and directional inputs here.
    bool IsInspecting() const { return Cursor.Expanded; }
    FReply Fold()
    {
        Cursor.Expanded=false;
        Inspection->SetVisibility(EVisibility::Collapsed);
        return FReply::Handled().SetUserFocus(Toggle.ToSharedRef(),EFocusCause::Navigation);
    }
    void Step(int Direction)
    {
        if (!Cursor.Expanded) return;
        Cursor.Step(Card,Direction,1);
        Reveal();
    }

private:
    static FText Number(std::size_t V) { return FText::AsNumber(static_cast<int32>(V)); }
    static FText Status(const FRow& Row)
    {
        if (Row.Member.Reserved) return NSLOCTEXT("Quartermaster","Held","Reserved");
        if (Row.Member.Protected) return NSLOCTEXT("Quartermaster","Safe","★ Protected");
        return NSLOCTEXT("Quartermaster","Free","Available");
    }
    TSharedRef<SWidget> Action(TSharedPtr<SButton>& Button,FText Label,FChoice Mode)
    {
        return SAssignNew(Button,SButton).OnClicked_Lambda([this,Mode]{
            if (OnPick) OnPick(Card,Mode,Mode==FChoice::Exact ? Cursor.Focus : FRef{});
            return FReply::Handled();
        })[SNew(STextBlock).Font(Font).Text(Label).AutoWrapText(true)];
    }
    FReply ToggleList()
    {
        if (Cursor.Expanded) return Fold();
        if (Entries.IsEmpty()) return FReply::Handled();
        Cursor.Expanded=true;
        Inspection->SetVisibility(EVisibility::Visible);
        Reveal();
        return FReply::Handled().SetUserFocus(List.ToSharedRef(),EFocusCause::Navigation);
    }
    void Reveal()
    {
        if (!Entries.IsValidIndex(int32(Cursor.Index))) return;
        const FEntry E=Entries[int32(Cursor.Index)];
        List->SetSelection(E,ESelectInfo::Direct);
        List->RequestScrollIntoView(E);
        Inspect(E,ESelectInfo::Direct);
    }
    TSharedRef<ITableRow> MakeEntry(FEntry Entry,const TSharedRef<STableViewBase>& Owner)
    {
        const auto& R=*Entry;
        const FText Label=FText::Format(NSLOCTEXT("Quartermaster","Specimen","Twig {0} · {1}{2}"),
            FText::AsNumber(R.Member.Ref.Item),Status(R),R.Member.Ref==Cursor.Selected ?
            NSLOCTEXT("Quartermaster","Chosen"," · Selected") : FText::GetEmpty());
        return SNew(STableRow<FEntry>,Owner).Padding(FMargin(8,6))
            [SNew(STextBlock).Font(Font).AutoWrapText(true).Text(Label)];
    }
    void Inspect(FEntry Entry,ESelectInfo::Type)
    {
        if (!Entry || !Entries.Contains(Entry)) return;
        Cursor.Focus=Entry->Member.Ref;
        Cursor.Refresh(Card,1);
        const auto Unknown=NSLOCTEXT("Quartermaster","Unknown","Unknown");
        const auto Grain=Entry->GrainDegrees ?
            FText::Format(NSLOCTEXT("Quartermaster","Angle","{0}°"),FText::AsNumber(*Entry->GrainDegrees)) : Unknown;
        const auto Condition=(Entry->Facts.Known & Quartermaster::KnownCondition) ?
            FText::AsPercent(double(Entry->Facts.ConditionPpm)/1000000.) : Unknown;
        Details->SetText(FText::Format(NSLOCTEXT("Quartermaster","Details",
            "Grain {0} · Condition {1}\nOrigin {2}"),Grain,Condition,Origin ? Origin(*Entry) : Unknown));
        Exact->SetEnabled(OnPick && Entry->Eligible());
        Favorite->SetVisibility(OnMark && MayMark ? EVisibility::Visible : EVisibility::Collapsed);
        Favorite->SetEnabled(OnMark && MayMark && !Entry->Member.Reserved && MayMark(Cursor.Focus));
        Keep->SetText(Entry->Member.Protected ? NSLOCTEXT("Quartermaster","Release","Remove favorite")
            : NSLOCTEXT("Quartermaster","Keep","Keep as favorite"));
    }
    FReply MarkFocused()
    {
        if (OnMark && MayMark && MayMark(Cursor.Focus) && Entries.IsValidIndex(int32(Cursor.Index)))
        {
            const auto& M=Entries[int32(Cursor.Index)]->Member;
            if (M.Ref==Cursor.Focus && !M.Reserved) OnMark(Card,M.Ref,!M.Protected);
        }
        return FReply::Handled();
    }

    TAttribute<FSlateFontInfo> Font;
    FSimpleDelegate OnEmptyFocus;
    FPick OnPick;
    FMark OnMark;
    FPermission MayMark;
    FOrigin Origin;
    FCard Card;
    Quartermaster::FieldCursor Cursor;
    TArray<FEntry> Entries;
    TSharedPtr<FList> List;
    TSharedPtr<SVerticalBox> Inspection;
    TSharedPtr<SButton> Toggle,Quick,Random,Exact,Favorite;
    TSharedPtr<STextBlock> Title,Summary,Details,Keep;
};
