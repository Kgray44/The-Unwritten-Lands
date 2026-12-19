#pragma once

#include "BuilderArt.h"
#include "Bearing.h"
#include "Widgets/SLeafWidget.h"
#include "FieldInk.h"
#include "../../Homestead/Homestead.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace WayfinderII::Workshop
{
class SProfileDrawing final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SProfileDrawing) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,EHomeKind InKind,FLinearColor InTint)
    {
        Kind=InKind;
        Tint=InTint;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return {118,84}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2f Size(Geo.GetLocalSize());
        const float S=FMath::Min(Size.X/48.f,Size.Y/40.f);
        Emblem(Kind,[&](std::initializer_list<FPoint> Line){
            TArray<FVector2f> Points;
            Points.Reserve(int32(Line.size()));
            for (auto P:Line) Points.Add(Size*.5f+FVector2f(P.X-24,P.Y-20)*S);
            FSlateDrawElement::MakeLines(Out,Layer,Geo.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Tint,true,2.6f);
        });
        return Layer;
    }
private:
    EHomeKind Kind=EHomeKind::Count;
    FLinearColor Tint;
};

class SCatalog final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCatalog) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FWayfinderSession> Player,TArray<EHomeKind> Recent,
        TFunction<void(EHomeKind)> InChoose)
    {
        Choose=MoveTemp(InChoose);
        Ink.Emplace(*Player);
        for (auto K:Recent) if (UHomeBuilder::Offers(K)) Pieces[int(ESection::Count)].AddUnique(K);
        for (int I=0;I<int(EHomeKind::Count);++I)
        {
            const auto K=EHomeKind(I);
            if (Section(K)!=ESection::Count && UHomeBuilder::Offers(K)) Pieces[int(Section(K))].Add(K);
        }
        for (int I=0;I<=int(ESection::Count);++I) if (!Pieces[I].IsEmpty()) Tabs.Add(I);
        Refresh();
    }
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& Event) override
    {
        Press={};
        if (Event.GetEffectingButton()==EKeys::RightMouseButton) Held=EKeys::RightMouseButton;
        return FReply::Handled();
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent& Event) override
    {
        if (Held==EKeys::RightMouseButton && Event.GetEffectingButton()==Held)
        {
            Held=EKeys::Invalid;
            Choose(EHomeKind::Count);
        }
        return FReply::Handled();
    }
    void OnFocusLost(const FFocusEvent&) override { Held=EKeys::Invalid; Press={}; }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override
    {
        const auto K=Event.GetKey();
        if (K==EKeys::Escape || K==EKeys::F10 || K==EKeys::Gamepad_Special_Right || K==EKeys::Gamepad_FaceButton_Right)
        {
            if (!Event.IsRepeat()) { Press={}; Held=K; }
        }
        else if (Tabs.Num())
        {
            auto& Set=Pieces[Tabs[Tab]];
            if (K==EKeys::PageUp || K==EKeys::Gamepad_LeftShoulder) ShowTab((Tab+Tabs.Num()-1)%Tabs.Num());
            else if (K==EKeys::PageDown || K==EKeys::Gamepad_RightShoulder) ShowTab((Tab+1)%Tabs.Num());
            else if (K==EKeys::Left || K==EKeys::Gamepad_DPad_Left) FocusPiece((Focus+Set.Num()-1)%Set.Num());
            else if (K==EKeys::Right || K==EKeys::Gamepad_DPad_Right) FocusPiece((Focus+1)%Set.Num());
            else if (K==EKeys::Down || K==EKeys::Gamepad_DPad_Down) FocusPiece(FMath::Min(Focus+4,Set.Num()-1));
            else if (K==EKeys::Up || K==EKeys::Gamepad_DPad_Up) FocusPiece(FMath::Max(Focus-4,0));
            else if (!Event.IsRepeat() && !Held.IsValid() && (K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Bottom))
            {
                Held=K;
                Press.Begin(int(Set[Focus]),true);
            }
        }
        return FReply::Handled();
    }
    FReply OnKeyUp(const FGeometry&,const FKeyEvent& Event) override
    {
        const auto Key=Event.GetKey();
        if (!Held.IsValid() || Key!=Held) return FReply::Handled();
        Held=EKeys::Invalid;
        const bool Back=Key!=EKeys::Enter && Key!=EKeys::Gamepad_FaceButton_Bottom;
        const auto Item=Tabs.IsEmpty() ? EHomeKind::Count : Pieces[Tabs[Tab]][Focus];
        const bool Commit=!Back && Press.Matches(int(Item));
        Press={};
        if (Back || Commit) Choose(Back ? EHomeKind::Count : Item);
        return FReply::Handled();
    }
private:
    ConfirmPress Press;
    FKey Held;
    uint64 Version=0;
    TArray<EHomeKind> Pieces[int(ESection::Count)+1];
    TArray<int32> Tabs;
    TOptional<FFieldInk> Ink;
    TFunction<void(EHomeKind)> Choose;
    int32 Tab=0,Focus=0;
    TArray<TSharedPtr<SBorder>> Frames;
    TSharedPtr<STextBlock> Detail;
    void ShowTab(int32 Index)
    {
        if (Index==Tab) return;
        Press={};
        Tab=Index;
        Focus=0;
        Refresh();
    }
    void FocusPiece(int32 Item)
    {
        if (!Frames.IsValidIndex(Item)) return;
        Frames[Focus]->SetBorderBackgroundColor(Ink->Sea);
        Focus=Item;
        Press.Observe(int(Pieces[Tabs[Tab]][Item]),true);
        Frames[Focus]->SetBorderBackgroundColor(Ink->Brass);
        Detail->SetText(FText::FromString(FString(TEXT("Preview    "))+UHomestead::NameOf(Pieces[Tabs[Tab]][Focus])));
    }
    void Refresh()
    {
        if (Tabs.IsEmpty()) return;
        ++Version;
        Frames.Reset();
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
        const auto Font=FCoreStyle::GetDefaultFontStyle("Bold",14);
        static const TCHAR* Sections[]={TEXT("Camp"),TEXT("Shelter"),TEXT("Structure"),TEXT("Furnishings"),TEXT("Shore"),TEXT("Recent")};
        auto Strip=SNew(SHorizontalBox);
        for (int I=0;I<Tabs.Num();++I)
        {
            Strip->AddSlot().AutoWidth().Padding(10,4)
            [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false)
                .OnClicked_Lambda([this,I,Page=Version]{
                    if (Page==Version && !Held.IsValid()) ShowTab(I);
                    return FReply::Handled();
                })
                [ SNew(STextBlock).Text(FText::FromString(Sections[Tabs[I]])).Font(Font)
                    .ColorAndOpacity(Tab==I ? Ink->Brass : Ink->Mist) ] ];
        }
        const auto& Items=Pieces[Tabs[Tab]];
        auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(6));
        for (int I=0;I<Items.Num();++I)
        {
            const EHomeKind K=Items[I];
            TSharedPtr<SBorder> Edge;
            Grid->AddSlot(I%4,I/4)
            [ SAssignNew(Edge,SBorder).BorderImage(White).Padding(2)
                [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink->Pine).Padding(3)
                    [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false)
                        .OnHovered_Lambda([this,I,Page=Version]{ if (Page==Version) FocusPiece(I); })
                        .OnClicked_Lambda([this,K,Page=Version]{
                            if (Page==Version && !Held.IsValid()) Choose(K);
                            return FReply::Handled();
                        })
                        [ SNew(SBox).WidthOverride(166).HeightOverride(134)
                            [ SNew(SVerticalBox)
                                +SVerticalBox::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
                                [ SNew(SProfileDrawing,K,Ink->Ivory) ]
                                +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,4)
                                [ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",13))
                                    .ColorAndOpacity(Ink->Ivory).Text(FText::FromString(UHomestead::NameOf(K))) ] ] ] ] ] ];
            Frames.Add(Edge);
            Edge->SetBorderBackgroundColor(Ink->Sea);
        }
        ChildSlot.HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(28)
        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [ SNew(SBox).WidthOverride(874*Ink->Scale)
                [ SNew(SScaleBox).Stretch(EStretch::UserSpecified).UserSpecifiedScale(Ink->Scale)
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink->Deep).Padding(24)
                        [ SNew(SVerticalBox)
                            +SVerticalBox::Slot().AutoHeight()[ Strip ]
                            +SVerticalBox::Slot().AutoHeight().Padding(0,14)[ Grid ]
                            +SVerticalBox::Slot().AutoHeight().Padding(6)
                            [ SAssignNew(Detail,STextBlock).Font(Font).ColorAndOpacity(Ink->Brass) ]
                            +SVerticalBox::Slot().AutoHeight().Padding(6)
                            [ SNew(STextBlock).Text(FText::FromString(TEXT("PgUp / PgDn   •   LB / RB    Category       Enter / A    Preview       Esc / B    Back")))
                                .Font(FCoreStyle::GetDefaultFontStyle("Regular",12)).ColorAndOpacity(Ink->Mist) ]
                        ] ] ] ] ];
        FocusPiece(Focus);
    }
};
}
