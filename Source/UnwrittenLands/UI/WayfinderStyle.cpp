#include "WayfinderMenu.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace Wayfinder
{
FSlateFontInfo Type(FName Face, int32 Points, int32 Tracking = 0)
{
    auto Font = FCoreStyle::GetDefaultFontStyle(Face, Points);
    Font.LetterSpacing = Tracking;
    return Font;
}

// The eight-point rose is drawn at viewport resolution. No imported texture,
// material animation, background capture, or second scene.
class SRose : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SRose) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&, FLinearColor InInk) { Ink = InInk; }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(72,72); }
    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
                  int32 Layer, const FWidgetStyle& Style, bool) const override
    {
        const auto Origin = FVector2f(G.GetLocalSize()) * .5f;
        auto Stroke = [&](TArray<FVector2f> Line, float Alpha, float Width = 1.f){
            auto Tint = Ink * Style.GetColorAndOpacityTint();
            Tint.A *= Alpha;
            FSlateDrawElement::MakeLines(Out, Layer, G.ToPaintGeometry(), MoveTemp(Line),
                ESlateDrawEffect::None, Tint, true, Width);
        };
        auto At = [Origin](int I, float R){
            const float A = I * UE_PI / 24.f;
            return Origin + FVector2f(FMath::Sin(A), -FMath::Cos(A)) * R;
        };
        TArray<FVector2f> Ring, Bezel;
        for (int I=0; I<=48; ++I)
        {
            Bezel.Add(At(I, 31));
            Ring.Add(At(I, 24));
            if (I%3) Stroke({At(I, 28.5f), At(I, 30.f)}, .53f);
            if (I%3 == 0) Stroke({At(I, 26), At(I, I%6 ? 28 : 31)}, .8f);
            if (I%6 == 0)
            {
                const auto Tip = At(I, I%12 ? 17.f : 34.f);
                Stroke({At(I-3, 6), Tip, At(I+3, 6)}, 1.f);
                Stroke({At(I, 3), Tip}, I%12 ? .5f : .95f);
            }
        }
        Stroke(MoveTemp(Ring), .67f);
        Stroke(MoveTemp(Bezel), .34f);
        Stroke({At(0, 3),At(12, 3),At(24, 3),At(36, 3),At(0, 3)},1.f);
        return Layer;
    }
private:
    FLinearColor Ink;
};

class SThirds : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SThirds) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&) {}
    FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
                  int32 Layer, const FWidgetStyle&, bool) const override
    {
        const auto Size = FVector2f(G.GetLocalSize());
        auto Line = [&](FVector2f A, FVector2f B){
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),{A,B},ESlateDrawEffect::None,FLinearColor(0,0,0,.34f),true,2.5f);
            FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),{A,B},ESlateDrawEffect::None,FLinearColor(1,1,1,.68f),true,1.f);
        };
        for (int32 I : {1,2})
        {
            const auto P = Size * (I/3.f);
            Line({P.X,0},{P.X,Size.Y});
            Line({0,P.Y},{Size.X,P.Y});
        }
        return Layer+1;
    }
};

class SShading : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SShading) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&, FLinearColor InSea, float Scale, bool ViewingPrint)
    {
        Sea = InSea;
        Width = Scale;
        // Keep a quiet surround behind the print, including letterbox space.
        EdgeOpacity = ViewingPrint ? .84f : 0.f;
    }
    FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
    int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
                  int32 Layer, const FWidgetStyle& Style, bool) const override
    {
        const auto Size = FVector2f(G.GetLocalSize());
        const float W = FMath::Min(Size.X, Size.Y * .61f * Width);
        TArray<FSlateGradientStop> Stops;
        auto Stop = [&](float X, float Alpha){
            auto Color = Sea;
            Color.A = FMath::Max(Alpha,EdgeOpacity) * Style.GetColorAndOpacityTint().A;
            Stops.Emplace(FVector2f(X, 0), Color);
        };
        Stop(0, .99f);
        Stop(W * .58f, .95f);
        Stop(W, .86f);
        if (Size.X > W)
        {
            const float Edge = FMath::Min(Size.X, W + Size.Y * .40f);
            Stop(FMath::Lerp(W,Edge,.24f),.69f);
            Stop(FMath::Lerp(W,Edge,.68f),.18f);
            Stop(Edge,0.f);
        }
        FSlateDrawElement::MakeGradient(Out, Layer, G.ToPaintGeometry(), MoveTemp(Stops), Orient_Vertical);
        return Layer;
    }
private:
    FLinearColor Sea;
    float Width = 1.f;
    float EdgeOpacity = 0.f;
};
}

void SWayfinderMenu::Compose()
{
    using namespace Wayfinder;
    const auto* HUD = Session->HUD.Get();
    const auto& Options = Page == EFieldPage::Interface ? Draft : Session->Preferences->Options;
    const auto Ivory = Options.HighContrast ? FLinearColor::White : HUD->Paper;
    const auto Brass = HUD->Brass;
    const float Scale = Options.Scale / 100.f;
    const FLinearColor Muted = Options.HighContrast ? Ivory : FLinearColor::FromSRGBColor(FColor(197,217,218));
    const auto* White = FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto& Flat = FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    if (Page == EFieldPage::Frame)
    {
        ChildSlot
        [
            SNew(SOverlay)
            + SOverlay::Slot()[ SNew(SThirds).Visibility(Thirds ? EVisibility::HitTestInvisible : EVisibility::Collapsed) ]
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(15)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(HUD->SlateSea).Padding(FMargin(18,10))
                [ SNew(STextBlock).Font(Type("Regular",13)).ColorAndOpacity(Ivory)
                    .Text(FText::FromString(TEXT("Arrows / D-pad   Pan & tilt      Space / X   Grid      Enter / A   Capture      Esc / B   Back"))) ] ]
        ];
        return;
    }
    TSharedRef<SVerticalBox> Book = SNew(SVerticalBox);
    auto Rule = [&]{
        Book->AddSlot().AutoHeight().Padding(0,10)
        [ SNew(SBox).HeightOverride(1)[ SNew(SBorder).BorderImage(White)
            .BorderBackgroundColor(FLinearColor(Brass.R, Brass.G, Brass.B, .44f)).Padding(0) ] ];
    };
    Book->AddSlot().AutoHeight()
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth()[ SNew(SRose, Brass) ]
        + SHorizontalBox::Slot().Padding(18,0).VAlign(VAlign_Center)
        [ SNew(STextBlock).Text(FText::FromString(Kicker)).Font(Type("Bold", 11, 195)).ColorAndOpacity(Brass) ]
    ];
    Book->AddSlot().AutoHeight().Padding(0,12,0,2)
    [ SNew(STextBlock).Text(FText::FromString(Page == EFieldPage::Home ? TEXT("T H E") : TEXT("F I E L D    B O O K")))
        .Font(Type("Regular", 12, 145)).ColorAndOpacity(Muted) ];
    Book->AddSlot().AutoHeight().Padding(0,0,0,10)
    [ SNew(SBox).HeightOverride(67)[ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
        .StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
        [ SNew(STextBlock).Text(FText::FromString(Title)).Font(Type("Light", 43, -12)).ColorAndOpacity(Ivory) ] ] ];
    Rule();
    Editor.Reset();
    if (Page == EFieldPage::Write) ComposeEditor(Book);
    Highlights.Reset();
    Markers.Reset();
    Names.Reset();
    const uint32 Version = Generation;
    for (int32 I = 0; I < Rows.Num(); ++I)
    {
        const auto& Row = Rows[I];
        auto& Highlight = Highlights.AddDefaulted_GetRef();
        auto& Marker = Markers.AddDefaulted_GetRef();
        auto& Name = Names.AddDefaulted_GetRef();
        TSharedPtr<STextBlock> LocalValue;
        auto& ValueWidget = Page==EFieldPage::Performance ? MeterWidgets.AddDefaulted_GetRef() : LocalValue;
        auto Arrow = [this,I,Version,&Flat,Brass](int32 Direction) -> TSharedRef<SWidget>{
            if (!Rows[I].Change) return SNullWidget::NullWidget;
            return SNew(SBox).WidthOverride(32).HeightOverride(44)
                [ SNew(SButton).IsFocusable(false).ButtonStyle(&Flat).ContentPadding(0)
                    .HAlign(HAlign_Center).VAlign(VAlign_Center)
                    .OnClicked_Lambda([this,I,Version,Direction]{
                        if (Generation == Version && Rows.IsValidIndex(I) && Rows[I].Change)
                        {
                            auto Change = Rows[I].Change;
                            FocusRow(I);
                            Change(Direction);
                        }
                        return FReply::Handled();
                    })
                    [ SNew(STextBlock).Font(Type("Regular",19)).ColorAndOpacity(Brass)
                        .Text(FText::FromString(Direction > 0 ? TEXT("›") : TEXT("‹"))) ] ];
        };
        const bool Section=Page==EFieldPage::Settings && (I==3 || I==7);
        Book->AddSlot().AutoHeight().Padding(0,Section ? 12.f : 0.f,0,0)
        [
            SNew(SBox).HeightOverride(Page==EFieldPage::Settings ? 44.f : 47.f)
            [
                SNew(SButton).IsFocusable(false).ButtonStyle(&Flat).ContentPadding(0)
                .HAlign(HAlign_Fill).VAlign(VAlign_Fill).Visibility(Row.Execute ? EVisibility::Visible : EVisibility::HitTestInvisible)
                .OnHovered_Lambda([this,I,Version]{ if (Generation == Version) FocusRow(I); })
                .OnClicked_Lambda([this,I,Version]{
                    if (Generation == Version) Choose(I);
                    return FReply::Handled();
                })
                [
                    SAssignNew(Highlight, SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent)
                    .Padding(FMargin(10,0,Row.Change ? 0 : 14,0)).VAlign(VAlign_Center)
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [ SNew(SBox).WidthOverride(25)
                            [ SAssignNew(Marker, STextBlock).Font(Type("Regular",12)).ColorAndOpacity(Brass) ] ]
                        + SHorizontalBox::Slot().VAlign(VAlign_Center)
                        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                            .HAlign(HAlign_Left)
                            [ SAssignNew(Name, STextBlock).Font(Type("Regular",18))
                                .Text(FText::FromString(Row.Label)).ColorAndOpacity(Row.Execute ? Ivory : Muted) ] ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0).VAlign(VAlign_Center)
                        [ Arrow(-1) ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [ SAssignNew(ValueWidget, STextBlock).Font(Type("Regular",13)).Text(FText::FromString(Row.Value)).ColorAndOpacity(Muted) ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [ Arrow(1) ]
                    ]
                ]
            ]
        ];
    }
    Rule();
    // Keep the book still as the focused row's help wraps or a probe changes.
    const bool LiveHint=HasRowHints || Page==EFieldPage::Print;
    Book->AddSlot().AutoHeight().Padding(0,6,0,0)
    [ SNew(SBox).MinDesiredHeight(LiveHint ? 80.f : 0.f)
        [ SAssignNew(Description, STextBlock).Text(FText::FromString(Detail)).WrapTextAt(452).LineHeightPercentage(1.14f)
            .Font(Type("Regular",14)).ColorAndOpacity(Ivory) ] ];
    Book->AddSlot().AutoHeight().Padding(0,22,0,0)
    [ SNew(STextBlock).Text(FText::FromString(Rows.ContainsByPredicate([](const FFieldRow& R){ return !!R.Change; }) ?
        TEXT("↑ ↓  Move     ← →  Adjust     Enter / A  Select     Esc / B  Back") :
        TEXT("↑ ↓   Move       Enter / A   Select       Esc / B   Back")))
        .Font(Type("Regular",12)).ColorAndOpacity(Muted) ];
    TSharedRef<SWidget> Content =
        SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Left).VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(570).MinDesiredHeight(875.f / Scale).Padding(FMargin(62,26,52,26))
                .VAlign(VAlign_Center)[ Book ]
        ];
    if (Page==EFieldPage::Print && PrintImage)
    {
        // Reserve real layout space for each side so the photograph cannot
        // cover the controls on a narrow viewport or at large interface sizes.
        const auto Controls=Content;
        Content=SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(.40f*Scale)[ Controls ]
            + SHorizontalBox::Slot().FillWidth(1.f-.40f*Scale).Padding(0,30,34,30)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(HUD->SlateSea).Padding(10)
                    [ PrintImage.ToSharedRef() ] ] ];
    }
    ChildSlot
    [
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SShading, Options.HighContrast ? FLinearColor::Black : HUD->SlateSea, Scale, Page==EFieldPage::Print && PrintImage.IsValid())
            .Visibility(EVisibility::HitTestInvisible) ]
        + SOverlay::Slot()[ Content ]
    ];
}
