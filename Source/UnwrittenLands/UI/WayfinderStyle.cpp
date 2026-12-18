#include "WayfinderMenu.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace Wayfinder
{
// Slate retains the style pointer. Keep the same handle width when
// hovering so that pressing and dragging use identical coordinates.
static const FSliderStyle& BookSlider()
{
    static const FSliderStyle Slider=[]{
        FSliderStyle Result=FCoreStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
        const FSlateRoundedBoxBrush Thumb(FLinearColor::White,FVector2D(14.,14.));
        const FSlateRoundedBoxBrush Hover(FLinearColor::White,FVector2D(14.,19.));
        Result.SetNormalThumbImage(Thumb).SetHoveredThumbImage(Hover);
        return Result;
    }();
    return Slider;
}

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

const FWayfinderOptions& SWayfinderMenu::ReadingOptions() const
{
    const auto SourcePage=Page==EFieldPage::Confirm && Discarding ? ReturnTo : Page;
    return SourcePage==EFieldPage::Interface || SourcePage==EFieldPage::Settings ? Draft : Session->Preferences->Options;
}

FText SWayfinderMenu::BookKeys() const
{
    // A mouse click can give the text editor focus without moving the row.
    // Keep the footer in sync with both the caret and keyboard navigation.
    static const FText Writing=FText::FromString(TEXT("Enter   Finish typing      Then choose Save entry"));
    static const FText Adjust=FText::FromString(TEXT("↑ ↓  Move     ← →  Adjust     Enter / A  Select     Esc / B  Back"));
    static const FText Select=FText::FromString(TEXT("↑ ↓   Move       Enter / A   Select       Esc / B   Back"));
    if (Page==EFieldPage::Write && HasFocusedDescendants()) return Writing;
    return Rows.IsValidIndex(Focus) && Rows[Focus].Change ? Adjust : Select;
}

void SWayfinderMenu::Compose()
{
    using namespace Wayfinder;
    ChangeStatus.Reset();
    SettingsKeys.Reset();
    if (InSettings()) { ComposeSettings(); return; }
    const auto* HUD = Session->HUD.Get();
    const auto& Options=ReadingOptions();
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
    if (Page==EFieldPage::Home)
        Book->AddSlot().AutoHeight().Padding(0,12,0,2)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("T H E")))
            .Font(Type("Regular",12,145)).ColorAndOpacity(Muted) ];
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
        const bool Section=(Page==EFieldPage::Home && (Row.Label==TEXT("Settings") || Row.Label==TEXT("Journey Together"))) ||
            (Page==EFieldPage::Journal && Row.Label==TEXT("Save this spot"));
        Book->AddSlot().AutoHeight().Padding(0,Section ? 12.f : 0.f,0,0)
        [
            SNew(SBox).HeightOverride(47.f)
            .Visibility(Page==EFieldPage::Home && !Row.Execute ? EVisibility::Collapsed : EVisibility::Visible)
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
    if (Browsing.Last()>0)
    {
        // Dragging changes the caption only. Rebuild and request a preview
        // once, when the pointer lets go of this exact page's slider.
        const TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
        const auto DestinationPage=MakeShared<int32>(Browsing.Current());
        const auto Caption=SNew(STextBlock).Font(Type("Regular",12)).ColorAndOpacity(Ivory)
            .Text(BrowseLabel(Browsing.Current()));
        Book->AddSlot().AutoHeight().Padding(0,12,0,3)
        [ SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [ SNew(SBox).WidthOverride(150)[ Caption ] ]
            + SHorizontalBox::Slot().VAlign(VAlign_Center)
            [ SNew(SBox).HeightOverride(38)
                [ SNew(SSlider).Style(&BookSlider()).IsFocusable(false).IndentHandle(false)
                    .SliderHandleColor(Options.HighContrast ? Ivory : Brass)
                    .SliderBarColor(Muted).MinValue(0.f).MaxValue(float(Browsing.Last()))
                    .StepSize(1.f).MouseUsesStep(true).Value(float(Browsing.Current()))
                    .OnValueChanged_Lambda([Weak,Version,DestinationPage,Caption](float Value){
                        const auto Panel=Weak.Pin();
                        if (!Panel || Panel->Generation!=Version) return;
                        const int32 Number=FMath::Clamp(FMath::RoundToInt(Value),0,Panel->Browsing.Last());
                        if (*DestinationPage==Number) return;
                        *DestinationPage=Number;
                        Caption->SetText(Panel->BrowseLabel(Number));
                    })
                    .OnMouseCaptureEnd_Lambda([Weak,Version,DestinationPage]{
                        const auto Panel=Weak.Pin();
                        if (Panel && Panel->Generation==Version && Panel->Browsing.Current()!=*DestinationPage)
                            Panel->TurnPage(*DestinationPage,Panel->Browsing.FirstRow);
                    }) ] ] ];
        Book->AddSlot().AutoHeight().Padding(0,6,0,0)
        [ SNew(STextBlock).Font(Type("Regular",11)).ColorAndOpacity(Muted).WrapTextAt(452)
            .Text(FText::FromString(TEXT("PgUp / PgDn   or   LB / RB   Page      Home / End   First / last"))) ];
    }
    Rule();
#if WAYFINDER_HAS_JOURNEY
    // Keep the observation independent of the currently focused action and
    // its refusal text. Reserve its height while an unpaused throw is moving.
    if (ShoreStatus)
        Book->AddSlot().AutoHeight().Padding(0,5,0,4)
        [ SNew(SBox).MinDesiredHeight(26)[ ShoreStatus.ToSharedRef() ] ];
#endif
    // Keep the book still as the focused row's help wraps or a probe changes.
    const bool LiveHint=HasRowHints || Page==EFieldPage::Print;
    Book->AddSlot().AutoHeight().Padding(0,6,0,0)
    [ SNew(SBox).MinDesiredHeight(LiveHint ? 80.f : 0.f)
        [ SAssignNew(Description, STextBlock).Text(FText::FromString(Detail)).WrapTextAt(452).LineHeightPercentage(1.14f)
            .Font(Type("Regular",14)).ColorAndOpacity(Ivory) ] ];
    Book->AddSlot().AutoHeight().Padding(0,22,0,0)
    [ SNew(STextBlock).Text(this,&SWayfinderMenu::BookKeys)
        .Font(Type("Regular",12)).ColorAndOpacity(Muted) ];
    TSharedRef<SWidget> Content =
        SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Left).VAlign(VAlign_Center)
        [
            SNew(SBox).WidthOverride(570).MinDesiredHeight(875.f / Scale).Padding(FMargin(62,26,52,26))
                .VAlign(VAlign_Center)[ Book ]
        ];
    if (Folio)
    {
        const auto Navigation=Content;
        // Keep a clear centre sight line between the tools and their readings.
        const float LeftShare=Page==EFieldPage::Instruments ? FMath::Max(.42f,.40f*Scale) : .40f*Scale;
        Content=SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(LeftShare)[ Navigation ]
            + SHorizontalBox::Slot().FillWidth(1.f-LeftShare).Padding(14,36,58,36)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                .HAlign(Page==EFieldPage::Instruments ? HAlign_Right : HAlign_Center)
                [ SNew(SBox).WidthOverride(640).HeightOverride(660)[ Folio.ToSharedRef() ] ] ];
    }
    else if ((Page==EFieldPage::Print || Page==EFieldPage::PlacePhoto) && PrintImage)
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
        + SOverlay::Slot()[ SNew(SShading, Options.HighContrast ? FLinearColor::Black : HUD->SlateSea, Scale,
            (Page==EFieldPage::Print || Page==EFieldPage::PlacePhoto) && PrintImage.IsValid())
            .Visibility(EVisibility::HitTestInvisible) ]
        + SOverlay::Slot()[ Content ]
    ];
}

void SWayfinderMenu::ComposeSettings()
{
    using namespace Wayfinder;
    const auto* HUD=Session->HUD.Get();
    const bool Overview=Page==EFieldPage::Settings;
    const auto& Options=ReadingOptions();
    const auto Ivory=Options.HighContrast ? FLinearColor::White : HUD->Paper;
    const auto Sea=Options.HighContrast ? FLinearColor::Black : HUD->SlateSea;
    const auto Brass=HUD->Brass;
    const auto Muted=Options.HighContrast ? Ivory : FLinearColor::FromSRGBColor(FColor(182,207,209));
    const auto Line=FLinearColor(Brass.R,Brass.G,Brass.B,.32f);
    const auto Tint=FLinearColor(Brass.R,Brass.G,Brass.B,.07f);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto& Flat=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    const uint32 Version=Generation;
    const int32 Active=SectionForPage();
    const int32 Cut=Overview ? Sections.Num() : 0;
    const int32 Count=Sections.Num()-1;
    const float RowHeight=Options.Scale>=130 ? 37.f : Options.Scale>=115 ? 41.f : 46.f;
    Editor.Reset();
    Highlights.SetNum(Rows.Num());
    Markers.SetNum(Rows.Num());
    Names.SetNum(Rows.Num());
    auto Rule=[&](){
        return SNew(SBox).HeightOverride(1)[ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Line).Padding(0) ];
    };
    auto Caption=[&](const FString& Text){
        return SNew(STextBlock).Text(FText::FromString(Text)).Font(Type("Bold",10,145)).ColorAndOpacity(Muted);
    };
    // Stable, named destinations. Rebuilds may happen between press and
    // release, so an old button must never act on a new row at that index.
    auto Link=[&](const FString& Label,bool Selected,TFunction<void()> Go,bool Small=false){
        const auto Tile=SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent)
            .Padding(FMargin(Small ? 4.f : 16.f,0)).VAlign(VAlign_Center)
            .HAlign(Small ? HAlign_Center : HAlign_Left)
            [ SNew(STextBlock).Text(FText::FromString(Label)).Font(Type(Selected ? "Bold" : "Regular",Small ? 13 : 16))
                .ColorAndOpacity(Small && Selected ? Brass : Ivory) ];
        return SNew(SButton).IsFocusable(false).ButtonStyle(&Flat).ContentPadding(0)
            .HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            .OnHovered_Lambda([Tile,Selected,Tint]{ if (!Selected) Tile->SetBorderBackgroundColor(Tint); })
            .OnUnhovered_Lambda([Tile,Selected]{ if (!Selected) Tile->SetBorderBackgroundColor(FLinearColor::Transparent); })
            .OnClicked_Lambda([this,Version,Go]{
                if (Version==Generation) Go();
                return FReply::Handled();
            })
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth()
                [ SNew(SBox).WidthOverride(Small ? 0.f : 3.f)
                    [ SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(Selected ? Brass : FLinearColor::Transparent) ] ]
                + SHorizontalBox::Slot()
                [ SNew(SVerticalBox)
                    + SVerticalBox::Slot()[ Tile ]
                    + SVerticalBox::Slot().AutoHeight()
                    [ SNew(SBox).HeightOverride(Small ? 2.f : 0.f)
                        [ SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(Selected ? Brass : FLinearColor::Transparent) ] ] ]
            ];
    };
    auto Item=[&](int32 I,bool Side=false,bool Command=false)->TSharedRef<SWidget>{
        const auto& Row=Rows[I];
        const bool Slider=Row.Percent!=nullptr;
        const bool Primary=Command && Row.Label==TEXT("Apply");
        const bool Enabled=!!Row.Execute;
        const bool Toggle=Row.Value==TEXT("On") || Row.Value==TEXT("Off");
        auto Arrow=[&,I](int32 Direction)->TSharedRef<SWidget>{
            if (!Row.Change) return SNullWidget::NullWidget;
            return SNew(SBox).WidthOverride(36)
            [ SNew(SButton).IsFocusable(false).ButtonStyle(&Flat).ContentPadding(0)
                .HAlign(HAlign_Center).VAlign(VAlign_Center)
                .OnClicked_Lambda([this,I,Version,Direction]{
                    if (Version==Generation && Rows.IsValidIndex(I) && Rows[I].Change)
                    {
                        FocusRow(I);
                        auto Change=Rows[I].Change;
                        Change(Direction);
                    }
                    return FReply::Handled();
                })
                [ SNew(STextBlock).Font(Type("Regular",21)).ColorAndOpacity(Brass)
                    .Text(FText::FromString(Direction>0 ? TEXT("›") : TEXT("‹"))) ] ];
        };
        TSharedPtr<STextBlock> LocalValue;
        auto& Value=Page==EFieldPage::Performance ? MeterWidgets.AddDefaulted_GetRef() : LocalValue;
        const auto ValueLabel=SAssignNew(Value,STextBlock).Font(Type("Regular",14))
            .Text(FText::FromString(Side ? FString() : Row.Value))
            .ColorAndOpacity(Toggle && Row.Value==TEXT("On") ? Brass : Muted);
        TSharedRef<SWidget> Track=SNullWidget::NullWidget;
        if (Slider)
        {
            // The stock dark slider track disappeared against the sea, in
            // particular in high contrast. Draw the value up to the thumb.
            const auto Pixels=[Min=Row.MinPercent,Max=Row.MaxPercent](int32 V){
                return 154.f*FMath::Clamp(float(V-Min)/float(Max-Min),0.f,1.f);
            };
            const int32 Initial=*Row.Percent<0 ? 100 : *Row.Percent;
            const auto Fill=SNew(SBox).WidthOverride(Pixels(Initial)).HeightOverride(4)
                [ SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(Brass) ];
            Track=SNew(SBox).WidthOverride(168).HeightOverride(32)
            [ SNew(SOverlay)
                + SOverlay::Slot().Padding(7,0).VAlign(VAlign_Center)
                [ SNew(SBox).HeightOverride(4).Visibility(EVisibility::HitTestInvisible)
                    [ SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(Muted.CopyWithNewOpacity(Options.HighContrast ? .46f : .32f)) ] ]
                + SOverlay::Slot().Padding(7,0).HAlign(HAlign_Left).VAlign(VAlign_Center)
                [ Fill ]
                + SOverlay::Slot()
                [ SNew(SSlider).Style(&BookSlider()).IsFocusable(false).IndentHandle(false)
                    .SliderHandleColor(Options.HighContrast ? Ivory : Brass).SliderBarColor(FLinearColor::Transparent)
                    .MinValue(Row.MinPercent).MaxValue(Row.MaxPercent).StepSize(5.f).MouseUsesStep(true)
                    .Value(float(Initial))
                    .OnMouseCaptureBegin_Lambda([this,I,Version]{ if (Version==Generation) FocusRow(I); })
                    .OnValueChanged_Lambda([this,I,Version,ValueLabel,Pixels,Fill](float Position){
                        if (Version!=Generation || !Rows.IsValidIndex(I)) return;
                        auto& Current=Rows[I];
                        const int32 V=FMath::Clamp(FMath::RoundToInt(Position/5.f)*5,Current.MinPercent,Current.MaxPercent);
                        *Current.Percent=V;
                        Current.Value=FString::Printf(TEXT("%d%%"),V);
                        Fill->SetWidthOverride(Pixels(V));
                        ValueLabel->SetText(FText::FromString(Current.Value));
                        if (ChangeStatus) ChangeStatus->SetText(HasChanges() ? FText::FromString(TEXT("Unapplied changes")) : FText::GetEmpty());
                    }) ] ];
        }
        return SNew(SBox).HeightOverride(RowHeight)
        [
            SNew(SButton).IsFocusable(false).ButtonStyle(&Flat).ContentPadding(0)
            .Visibility(Enabled ? EVisibility::Visible : EVisibility::HitTestInvisible)
            .HAlign(HAlign_Fill).VAlign(VAlign_Fill)
            .OnHovered_Lambda([this,I,Version]{ if (Version==Generation) FocusRow(I); })
            .OnClicked_Lambda([this,I,Version]{
                if (Version==Generation) Choose(I);
                return FReply::Handled();
            })
            [
                SAssignNew(Highlights[I],SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent)
                .Padding(FMargin(8,0,Row.Change ? 0 : 13,0)).VAlign(VAlign_Center)
                [
                    SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [ SNew(SBox).WidthOverride(19)
                        [ SAssignNew(Markers[I],STextBlock).Font(Type("Regular",11)).ColorAndOpacity(Brass) ] ]
                    + SHorizontalBox::Slot().VAlign(VAlign_Center)
                    [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                        .HAlign(Command ? HAlign_Center : HAlign_Left)
                        [ SAssignNew(Names[I],STextBlock).Font(Type(Primary ? "Bold" : "Regular",16))
                            .Text(FText::FromString(Side && Row.Label==TEXT("Back") ? FString(TEXT("Back to menu")) : Row.Label))
                            .ColorAndOpacity(Enabled ? Ivory : Muted) ] ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0)[ Track ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Arrow(-1) ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                    [ SNew(SBox).MinDesiredWidth(Slider ? 62.f : 0.f).HAlign(HAlign_Center)[ ValueLabel ] ]
                    + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ Arrow(1) ]
                ]
            ]
        ];
    };

    const auto Rail=SNew(SVerticalBox);
    const auto Body=SNew(SVerticalBox);
    const auto Commands=SNew(SHorizontalBox);
    Rail->AddSlot().AutoHeight().Padding(0,0,0,15)
    [ SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth()[ SNew(SRose,Brass) ]
        + SHorizontalBox::Slot().Padding(14,0,0,0).VAlign(VAlign_Center)
            [ SNew(STextBlock).Text(FText::FromString(TEXT("Settings"))).Font(Type("Light",29)).ColorAndOpacity(Ivory) ] ];
    Rail->AddSlot().AutoHeight()[ Rule() ];
    Rail->AddSlot().AutoHeight().Padding(0,10,0,0)
    [ SNew(SBox).HeightOverride(RowHeight)
        [ Link(TEXT("Overview"),Overview,[this]{ if (Page==EFieldPage::Settings) FocusRow(Sections.Num()); else SwitchSection(INDEX_NONE); }) ] ];
    for (int32 I=0; I<Count; ++I)
    {
        if (I==0 || I==3 || I==7)
            Rail->AddSlot().AutoHeight().Padding(14,Options.Scale>=130 ? 9.f : 17.f,0,5)
            [ Caption(I==0 ? TEXT("SOUND & PICTURE") : I==3 ? TEXT("PLAY & ACCESS") : TEXT("TOOLS")) ];
        if (Overview) Rail->AddSlot().AutoHeight()[ Item(I,true) ];
        else
        {
            const bool Selected=Active==I;
            const bool Enabled=!!Sections[I].Execute;
            Rail->AddSlot().AutoHeight()
            [ SNew(SBox).HeightOverride(RowHeight).IsEnabled(Enabled)
                [ Link(Sections[I].Label,Selected,[this,I]{ SwitchSection(I); }) ] ];
        }
    }
    Rail->AddSlot().FillHeight(1)[ SNullWidget::NullWidget ];
    Rail->AddSlot().AutoHeight().Padding(0,10)[ Rule() ];
    if (Overview) Rail->AddSlot().AutoHeight()[ Item(Count,true) ];
    else Rail->AddSlot().AutoHeight()
        [ SNew(SBox).HeightOverride(RowHeight)[ Link(TEXT("Back to menu"),false,[this,Count]{ SwitchSection(Count); }) ] ];

    const bool CameraTabs=Page==EFieldPage::Camera && FWayfinderOptions::GazeTrial();
    const bool GraphicsTabs=Page==EFieldPage::Graphics;
    const FString Heading=Overview ? TEXT("Quick settings") : CameraTabs ? TEXT("Camera") : Title;
    const FString SectionLabel=Overview ? TEXT("OVERVIEW") : Sections[Active].Label.ToUpper();
    Body->AddSlot().AutoHeight().Padding(0,2,0,15)
    [
        SNew(SBox).HeightOverride(70)
        [ SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[ Caption(!Overview && Heading!=Sections[Active].Label ? SectionLabel : TEXT("WINDWARD")) ]
            + SVerticalBox::Slot().Padding(0,3,0,0)
            [ SNew(SHorizontalBox)
                + SHorizontalBox::Slot().VAlign(VAlign_Center)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
                    [ SNew(STextBlock).Text(FText::FromString(Heading)).Font(Type("Light",29)).ColorAndOpacity(Ivory) ] ]
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [ SAssignNew(ChangeStatus,STextBlock).Font(Type("Regular",13)).ColorAndOpacity(Brass)
                    .Text(HasChanges() ? FText::FromString(TEXT("Unapplied changes")) : FText::GetEmpty()) ] ] ]
    ];
    Body->AddSlot().AutoHeight()[ Rule() ];
    if (CameraTabs || GraphicsTabs)
    {
        const auto Tabs=SNew(SHorizontalBox);
        const TCHAR* CameraNames[]={TEXT("View"),TEXT("Movement"),TEXT("First person"),TEXT("Response"),TEXT("Stride")};
        const TCHAR* GraphicsNames[]={TEXT("Scene"),TEXT("Detail")};
        const int32 N=CameraTabs ? CameraTabCount() : UE_ARRAY_COUNT(GraphicsNames);
        for (int32 I=0; I<N; ++I)
            Tabs->AddSlot().Padding(1,0)
            [ Link(CameraTabs ? CameraNames[I] : GraphicsNames[I],(CameraTabs ? GazePage : QualityPage)==I,
                [this,I,CameraTabs]{
                    if (CameraTabs) ChangeCameraPage(I);
                    else { QualityPage=I; Show(Page); }
                },true) ];
        Body->AddSlot().AutoHeight().Padding(0,9,0,0)[ SNew(SBox).HeightOverride(38)[ Tabs ] ];
    }
    const auto Controls=SNew(SVerticalBox);
    for (int32 I=Cut; I<Rows.Num(); ++I)
    {
        const FString& Label=Rows[I].Label;
        const bool Command=Label==TEXT("Apply") || Label==TEXT("Cancel") || Label==TEXT("Back");
        if (Command) Commands->AddSlot().AutoWidth().Padding(6,0)[ SNew(SBox).WidthOverride(146)[ Item(I,false,true) ] ];
        else Controls->AddSlot().AutoHeight()[ Item(I) ];
    }
    Body->AddSlot().AutoHeight().Padding(0,12,0,12)[ Controls ];
    Body->AddSlot().FillHeight(1)[ SNullWidget::NullWidget ];
    Body->AddSlot().AutoHeight().Padding(0,7,0,10)
    [ SNew(SBox).MinDesiredHeight(68)
        [ SAssignNew(Description,STextBlock).Text(FText::FromString(Detail)).WrapTextAt(628).LineHeightPercentage(1.14f)
            .Font(Type("Regular",14)).ColorAndOpacity(Muted) ] ];
    Body->AddSlot().AutoHeight().Padding(0,0,0,10)[ Rule() ];
    Body->AddSlot().AutoHeight().HAlign(HAlign_Right)[ SNew(SBox).HeightOverride(46)[ Commands ] ];
    const auto Spread=SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(265)[ Rail ] ]
        + SHorizontalBox::Slot().AutoWidth().Padding(25,0)
        [ SNew(SBox).WidthOverride(1)[ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Line).Padding(0) ] ]
        + SHorizontalBox::Slot()[ Body ];
    const float Scale=Options.Scale/100.f;
    ChildSlot
    [
        SNew(SOverlay)
        + SOverlay::Slot()[ SNew(SShading,Sea,2.04f*Scale,false).Visibility(EVisibility::HitTestInvisible) ]
        + SOverlay::Slot()
        [
            SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Left).VAlign(VAlign_Center)
            [ SNew(SBox).WidthOverride(1060).MinDesiredHeight(870.f/Scale).Padding(FMargin(61,22,53,22)).VAlign(VAlign_Center)
                [ SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()[ SNew(SBox).MinDesiredHeight(676.f/Scale)[ Spread ] ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0,24,0,0)
                    [ SAssignNew(SettingsKeys,STextBlock).Font(Type("Regular",12)).ColorAndOpacity(Muted) ] ] ]
        ]
    ];
}
