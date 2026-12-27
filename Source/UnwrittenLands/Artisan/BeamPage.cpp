#include "BeamPage.h"
#include "../UI/WayfinderII/FieldInk.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace Artisan
{
// Actual longitudinal stock, measured on a single axis. Vertical hatching
// marks waste, diagonal lines mark reusable stock, and X marks a defect.
// No animation, tick, camera motion or global key binding.
class SBeamRule final : public SLeafWidget
{
    TSharedPtr<BeamStudy> View;
    FLinearColor Paper,Gold,Shadow;
public:
    SLATE_BEGIN_ARGS(SBeamRule) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<BeamStudy> Model,const WayfinderII::FFieldInk& Ink)
    {
        View=Model;
        Paper=Ink.Ivory; Gold=Ink.Brass; Shadow=Ink.Deep;
        SetCanTick(false);
    }
    FVector2D ComputeDesiredSize(float) const override { return {440.,86.}; }
    int32 OnPaint(const FPaintArgs&,const FGeometry& Geo,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle&,bool) const override
    {
        const auto& B=View->Survey.Wood;
        const auto& Y=View->Yield;
        const float Span=FMath::Max(0.f,float(Geo.GetLocalSize().X)-8.f);
        if (B.LengthMm<=0 || Span<12.f) return Layer;
        const auto X=[&](int64 Mm){ return 4.f+Span*float(Mm)/B.LengthMm; };
        const auto Stroke=[&](TArray<FVector2f> Points,FLinearColor Tint,float Weight) {
            FSlateDrawElement::MakeLines(Out,Layer+1,Geo.ToPaintGeometry(),MoveTemp(Points),
                ESlateDrawEffect::None,Tint,true,Weight);
        };
        const float End=X(B.LengthMm);
        Stroke({{4,21},{End,21},{End,66},{4,66},{4,21}},Paper,1.5f);
        for (int32 Mm=0;Mm<=B.LengthMm;Mm+=100)
            Stroke({{X(Mm),21},{X(Mm),Mm%500 ? 16.f : 9.f}},Paper,1.f);
        if (Y.Beam.End>Y.Beam.Begin)
        {
            const float L=X(Y.Beam.Begin),R=X(Y.Beam.End);
            FSlateDrawElement::MakeBox(Out,Layer,Geo.ToPaintGeometry(FVector2f(R-L,44.f),
                FSlateLayoutTransform(FVector2f(L,22.f))),FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None,Gold);
            for (float Row : {31.f,41.f,50.f,58.f})
                Stroke({{L,Row},{L+.32f*(R-L),Row-3},{L+.58f*(R-L),Row+2},{R,Row}},Shadow,.9f);
            const float At=View->Intent.Mark.FromTail ? L : R;
            Stroke({{At-6,76},{At,69},{At+6,76}},Gold,3.f);
            const float A=X(Y.Offcut.Begin),Z=X(Y.Offcut.End);
            for (float U=A;U<Z;U+=9.f)
                Stroke({{U,65},{FMath::Min(U+8.f,Z),22}},Paper,1.5f);
            for (auto Gap : {Quartermaster::Segment{0,View->Survey.HeadLoss},
                Quartermaster::Segment{B.LengthMm-View->Survey.TailLoss,B.LengthMm}})
                for (float U=X(Gap.Begin);U<X(Gap.End);U+=4.f)
                    Stroke({{U,22},{U,65}},Paper,1.f);
            if (Y.Kerf)
                Stroke({{At,14},{At,68}},Paper,2.f);
        }
        for (const auto& D:B.Defects)
        {
            if (D==Defect{}) continue;
            const float At=(X(D.BeginMm)+X(D.EndMm))*.5f;
            const float W=FMath::Max(6.f,(X(D.EndMm)-X(D.BeginMm))*.5f);
            for (float Sign : {-1.f,1.f})
            {
                Stroke({{At-W,43.f-13.f*Sign},{At+W,43.f+13.f*Sign}},Shadow,7.f);
                Stroke({{At-W,43.f-13.f*Sign},{At+W,43.f+13.f*Sign}},Paper,2.f);
            }
        }
        return Layer+1;
    }
};

class SBeamPage final : public SCompoundWidget
{
    TSharedPtr<BeamStudy> View;
    TSharedPtr<SBeamRule> Rule;
    TSharedPtr<SButton> Prepare,Back,Turn;
    FBeamPageActions Actions;
    FString Result;
    bool Closed=false;

    FString Reason() const
    {
        if (!Result.IsEmpty()) return Result;
        if (Closed || !Actions.Check || !Actions.Submit) return TEXT("Bench unavailable");
        if (View->Yield.Fit!=TimberFit::Ready) return UTF8_TO_TCHAR(View->Reason());
        return Actions.Check(*View);
    }
    FReply Edit(int32 Delta)
    {
        if (!Closed)
        {
            if (!Delta) View->Turn();
            else if (Delta==2) View->Reset();
            else View->Step(Delta);
            Rule->Invalidate(EInvalidateWidgetReason::Paint);
            if ((Delta==1 || Delta==-1) && !View->CanStep(Delta))
                return FocusMark();
        }
        return FReply::Handled();
    }
    FReply Cut()
    {
        if (Reason().IsEmpty())
        {
            Closed=true;
            const auto Status=Actions.Submit(*View);
            if (Status==BeamResult::Accepted || Status==BeamResult::Replay)
                Result=View->Yield.Spare.Dry ? TEXT("Beam prepared. Offcut on the rack.") : TEXT("Beam prepared.");
            else if (Status==BeamResult::PublicationFailed)
                Result=TEXT("The cut could not be saved. Inspect the timber again.");
            else Result=TEXT("Cut refused. Check the stock and your reservation.");
            return FReply::Handled().SetUserFocus(Back.ToSharedRef(),EFocusCause::Navigation);
        }
        return FReply::Handled();
    }
public:
    FReply FocusMark() const
    {
        const auto Target=Closed ? Back : (Reason().IsEmpty() ? Prepare : Turn);
        return FReply::Handled().SetUserFocus(Target.ToSharedRef(),EFocusCause::Navigation);
    }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnFocusReceived(const FGeometry&,const FFocusEvent&) override { return FocusMark(); }
    SLATE_BEGIN_ARGS(SBeamPage) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&,const WayfinderII::FFieldInk& Ink,const BeamStudy& Study,FBeamPageActions In)
    {
        Actions=MoveTemp(In);
        const auto Model=MakeShared<BeamStudy>(Study);
        View=Model;
        const auto Font=[&](int32 Size) {
            return FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Size*Ink.Scale));
        };
        const auto& B=Study.Survey.Wood;
        const auto SizeText=FString::Printf(TEXT("Usable %s    /    %s × %s    /    %.1f%% condition    /    %.1f%% moisture"),
            *Actions.Length(Study.Yield.Useful),*Actions.Length(B.WidthMm),*Actions.Length(B.DepthMm),
            Study.Survey.ConditionPpm/10000.,B.MoisturePpm/10000.);
        const auto Tool=[&](const FString& Title,int32 Delta) {
            return SNew(SButton).ContentPadding(FMargin(12,8))
                .IsEnabled_Lambda([this,Delta]{ return !Closed && (Delta==0 || Delta==2 || View->CanStep(Delta)); })
                .OnClicked(this,&SBeamPage::Edit,Delta)
                [ SNew(STextBlock).Font(Font(13)).ColorAndOpacity(FSlateColor::UseForeground()).Text(FText::FromString(Title)) ];
        };
        Turn=Tool(TEXT("Other end"),0);
        const auto Step=Actions.Length(1);
        ChildSlot
        [
            SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink.Deep)
            .Padding(20)
            [
                SNew(SScrollBox)
                + SScrollBox::Slot()
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(STextBlock).Font(Font(22)).ColorAndOpacity(Ink.Ivory).Text(INVTEXT("Mark the beam")) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,6)
                    [ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Ink.Mist).AutoWrapText(true).Text(FText::FromString(SizeText)) ]
                    + SVerticalBox::Slot().AutoHeight()
                    [ SAssignNew(Rule,SBeamRule,Model,Ink) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,5)
                    [ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(Ink.Brass).AutoWrapText(true)
                      .Text_Lambda([this]{
                        const auto& Y=View->Yield;
                        if (Y.Fit!=TimberFit::Ready) return INVTEXT("Cut blocked");
                        const auto Remain=Y.Offcut.End-Y.Offcut.Begin;
                        FString Line=FString::Printf(TEXT("Beam %s · %.2f kg"),
                            *Actions.Length(View->Intent.Mark.Length),Y.Product.Total()/1000.);
                        if (!Remain) return FText::FromString(Line+TEXT("     /     No offcut"));
                        Line+=FString::Printf(TEXT("     /     Offcut %s · %.2f kg"),
                            *Actions.Length(int32(Remain)),Y.Spare.Total()/1000.);
                        if (View->ClearOffcutMm<Remain)
                            Line+=View->ClearOffcutMm ? FString::Printf(TEXT(" · Longest clear length %s"),
                                *Actions.Length(View->ClearOffcutMm)) : FString(TEXT(" · No clear section"));
                        return FText::FromString(Line);
                      }) ]
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(STextBlock).Font(Font(13)).ColorAndOpacity(Ink.Mist).AutoWrapText(true)
                      .Text_Lambda([this]{
                        const auto& Y=View->Yield;
                        if (Y.Fit!=TimberFit::Ready) return FText::GetEmpty();
                        return FText::FromString(FString::Printf(TEXT("Trim and sawdust   %lld g dry wood + %lld g water"),
                            static_cast<long long>(Y.Waste.Dry),static_cast<long long>(Y.Waste.Water)));
                      }) ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,14)
                    [
                        SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(6,6))
                        + SWrapBox::Slot()[ Turn.ToSharedRef() ]
                        + SWrapBox::Slot()[ Tool(FString(TEXT("Shorter  "))+Step,-1) ]
                        + SWrapBox::Slot()[ Tool(FString(TEXT("Longer  "))+Step,1) ]
                        + SWrapBox::Slot()[ Tool(TEXT("Suggested"),2) ]
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,12)
                    [ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(Ink.Ivory).AutoWrapText(true)
                        .Text_Lambda([this]{
                            const auto Why=Reason();
                            return FText::FromString(Why.IsEmpty() ? FString(UTF8_TO_TCHAR(View->Reason())) : Why);
                        }) ]
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(12,6))
                        + SWrapBox::Slot()
                        [ SAssignNew(Prepare,SButton).ContentPadding(FMargin(18,10))
                            .IsEnabled_Lambda([this]{return Reason().IsEmpty();}).OnClicked(this,&SBeamPage::Cut)
                            [ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(FSlateColor::UseForeground()).Text(INVTEXT("Prepare beam")) ] ]
                        + SWrapBox::Slot()
                        [ SAssignNew(Back,SButton).ContentPadding(FMargin(18,10))
                            .OnClicked_Lambda([this]{ Closed=true; if (Actions.Back) Actions.Back(); return FReply::Handled(); })
                            [ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(FSlateColor::UseForeground()).Text(INVTEXT("Back")) ] ]
                    ]
                ]
            ]
        ];
    }
};

TSharedRef<SWidget> MakeBeamPage(const WayfinderII::FFieldInk& Ink,const BeamStudy& Study,FBeamPageActions Actions)
{
    if (!Study.Selected || !Actions.Length || !Actions.Check || !Actions.Submit || !Actions.Back)
        return SNullWidget::NullWidget;
    return SNew(SBeamPage,Ink,Study,MoveTemp(Actions));
}
}
