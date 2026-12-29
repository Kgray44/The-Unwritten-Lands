#include "WayfinderMenu.h"
#include "../RunningBuild.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WayfinderII/Headland.h"
#include "../Verdant/CoveSelection.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "WayfinderLens.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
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

#include "WayfinderII/PauseArt.inl"

const FWayfinderOptions& SWayfinderMenu::ReadingOptions() const
{
    const auto SourcePage=Page==EFieldPage::Confirm && Discarding ? ReturnTo : Page;
    return SourcePage==EFieldPage::Interface || SourcePage==EFieldPage::Settings ? Draft : Session->Preferences->Options;
}

namespace {
class SFieldMaterialIcon final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SFieldMaterialIcon){} SLATE_END_ARGS()
    void Construct(const FArguments&,int32 InKind,FLinearColor InInk){Kind=InKind;Ink=InInk;}
    FVector2D ComputeDesiredSize(float) const override{return FVector2D(74,55);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FVector2f Scale=FVector2f(G.GetLocalSize())/FVector2f(74,55);
        const auto Line=[&](std::initializer_list<FVector2f> P,float Width=1.7f,float A=1.f){
            TArray<FVector2f> Points;for(auto V:P)Points.Add(V*Scale);auto Tone=Ink*Style.GetColorAndOpacityTint();Tone.A*=A;
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Tone,true,Width);
        };
        if(Kind==0){
            Line({{12,46},{29,34},{43,19},{59,9}},3);
            Line({{29,34},{18,19},{11,15}},1.8f);Line({{43,19},{50,29},{63,32}},1.8f);Line({{47,15},{37,5}},1.3f);
            Line({{9,49},{27,49},{45,49},{64,49}},1,.3f);
        }else if(Kind==1){
            for(int I=0;I<5;++I){const float Y=12.f+I*6.f;Line({{9,Y+3},{20,Y},{35,Y+5},{51,Y-1},{65,Y+2}},1.5f);}
            Line({{32,9},{40,9},{40,43},{32,43},{32,9}},2);
        }else{
            TArray<FVector2f> Ring;for(int I=0;I<=32;++I){float A=2.f*PI*I/32.f;Ring.Add(FVector2f(37+26*FMath::Cos(A),14+8*FMath::Sin(A))*Scale);}
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Ring),ESlateDrawEffect::None,Ink,true,2);
            Line({{11,14},{17,43},{25,48},{49,48},{57,43},{63,14}},2);
            for(int I=0;I<5;++I){float Y=22.f+I*5.f;Line({{13.f+I,Y},{61.f-I,Y}},1,.75f);}
            for(int I=0;I<5;++I){float X=19.f+I*9.f;Line({{X,20},{X+2,47}},1,.75f);}
        }
        return Layer;
    }
private:int32 Kind=0;FLinearColor Ink;
};
}

void SWayfinderMenu::ComposeGameplayMaterials()
{
    using namespace Wayfinder;
    const bool Craft=Page==EFieldPage::FieldCrafting;
    const auto* HUD=Session->HUD.Get();if(!HUD)return;
    const auto& Options=ReadingOptions();
    const FLinearColor Paper=Options.HighContrast?FLinearColor::White:HUD->Paper;
    const FLinearColor Brass=HUD->Brass;
    const FLinearColor Muted=Options.HighContrast?Paper:FLinearColor::FromSRGBColor(FColor(194,202,184));
    const FLinearColor Board=Options.HighContrast?FLinearColor::Black:FLinearColor(.026f,.044f,.040f,.98f);
    const FLinearColor Card=Options.HighContrast?FLinearColor(.08f,.08f,.08f,1.f):FLinearColor(.072f,.101f,.080f,1.f);
    const FLinearColor Edge(Brass.R*.45f,Brass.G*.45f,Brass.B*.45f,1);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto& Flat=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    ChapterScroll.Reset();SettingsKeys.Reset();ChangeStatus.Reset();Description.Reset();
    Highlights.Reset();Markers.Reset();Names.Reset();
    Highlights.SetNum(Rows.Num());Markers.SetNum(Rows.Num());Names.SetNum(Rows.Num());
    auto Left=SNew(SVerticalBox);auto Right=SNew(SVerticalBox);auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(5)).MinDesiredSlotWidth(151).MinDesiredSlotHeight(150);
    const uint32 Version=Generation;
    const auto MakeRow=[&](int32 I,bool Tile)->TSharedRef<SWidget>{
        const auto& R=Rows[I];
        TSharedPtr<STextBlock> Name,Marker;
        TSharedPtr<SBorder> Highlight;
        auto Body=SNew(SVerticalBox);
        if(Tile){
            const int32 Kind=R.Label.StartsWith(TEXT("Twig"))?0:R.Label.StartsWith(TEXT("Fiber"))?1:2;
            Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,3,0,8)[SNew(SFieldMaterialIcon,Kind,Brass)];
        }
        Body->AddSlot().AutoHeight().Padding(0,1)[SAssignNew(Name,STextBlock).Font(Type("Bold",Tile?15:14)).Text(FText::FromString(R.Label)).ColorAndOpacity(R.Execute?Paper:Muted).AutoWrapText(true)];
        if(!R.Value.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,5,0,0)[SNew(STextBlock).Font(Type("Regular",Tile?12:11)).Text(FText::FromString(R.Value)).ColorAndOpacity(Muted).AutoWrapText(true)];
        auto Widget=SNew(SBorder).BorderImage(White).BorderBackgroundColor(Edge).Padding(1)
            [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Card).Padding(0)
             [SNew(SButton).ButtonStyle(&Flat).IsFocusable(false).ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
              .IsEnabled(bool(R.Execute)).OnHovered_Lambda([this,I,Version]{if(Generation==Version)FocusRow(I);})
              .OnClicked_Lambda([this,I,Version]{if(Generation==Version)Choose(I);return FReply::Handled();})
              [SAssignNew(Highlight,SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent).Padding(Tile?12:10)
               [SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[SAssignNew(Marker,STextBlock).Font(Type("Bold",9)).ColorAndOpacity(Brass)]
                +SVerticalBox::Slot().AutoHeight()[Body]]]]];
        Highlights[I]=Highlight;Markers[I]=Marker;Names[I]=Name;return Widget;
    };
    for(int32 I=0;I<Rows.Num();++I){
        if(GameplayTileStart!=INDEX_NONE&&I>=GameplayTileStart&&I<GameplayTileEnd){
            int32 J=I-GameplayTileStart;Grid->AddSlot(J%4,J/4)[MakeRow(I,true)];
        }else if(GameplayTileStart!=INDEX_NONE&&I<GameplayTileStart){
            Left->AddSlot().AutoHeight().Padding(0,0,0,7)[MakeRow(I,false)];
        }else Right->AddSlot().AutoHeight().Padding(0,0,0,7)[MakeRow(I,false)];
    }
    Left->AddSlot().AutoHeight().Padding(0,8,0,4)[Grid];
    if(GameplayTileStart==GameplayTileEnd)Left->AddSlot().AutoHeight().Padding(12)[SNew(STextBlock).Text(FText::FromString(TEXT("Nothing in this section yet."))).Font(Type("Regular",16)).ColorAndOpacity(Muted)];
    Left->AddSlot().AutoHeight().Padding(6,12)[SNew(STextBlock).Text(FText::FromString(Craft?TEXT("Select a material slot to open the pack. A bench in the world is required."):TEXT("Select a tile to inspect the individual item, not just its stack."))).Font(Type("Regular",12)).ColorAndOpacity(Muted).AutoWrapText(true)];
    auto Inspector=SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Craft?TEXT("RECIPE / STATION"):TEXT("ITEM / CUSTODY"))).Font(Type("Bold",13,110)).ColorAndOpacity(Brass)]
        +SVerticalBox::Slot().AutoHeight().Padding(0,10)[SNew(STextBlock).Text(FText::FromString(GameplaySelection)).Font(Type("Regular",15)).ColorAndOpacity(Paper).AutoWrapText(true)]
        +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SAssignNew(Description,STextBlock).Text(FText::FromString(Detail)).Font(Type("Regular",12)).ColorAndOpacity(Muted).AutoWrapText(true)]
        +SVerticalBox::Slot().FillHeight(1).Padding(0,10,0,0)[SNew(SScrollBox)+SScrollBox::Slot()[Right]];
    ChildSlot[
        SNew(SOverlay)+SOverlay::Slot()[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.006f,.012f,.010f,.82f)).Padding(0).Visibility(EVisibility::HitTestInvisible)]
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(26)
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
         [SNew(SBox).WidthOverride(1320).HeightOverride(770)
          [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Edge).Padding(2)
           [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Board).Padding(28)
            [SNew(SVerticalBox)
             +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)+SHorizontalBox::Slot().AutoWidth()[SNew(SRose,Brass)]
               +SHorizontalBox::Slot().FillWidth(1).Padding(18,0)[SNew(SVerticalBox)
                  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Kicker)).Font(Type("Bold",12,180)).ColorAndOpacity(Brass)]
                  +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(Title)).Font(Type("Light",40,-8)).ColorAndOpacity(Paper)]]
               +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(GameplaySummary)).Font(Type("Bold",14)).ColorAndOpacity(Brass)]]
             +SVerticalBox::Slot().AutoHeight().Padding(0,14)[SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Edge)]]
             +SVerticalBox::Slot().FillHeight(1)[SNew(SHorizontalBox)
                 +SHorizontalBox::Slot().FillWidth(.64f).Padding(0,0,14,0)[SNew(SScrollBox)+SScrollBox::Slot()[Left]]
                 +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(1)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Edge)]]
                 +SHorizontalBox::Slot().FillWidth(.36f).Padding(18,0,0,0)[Inspector]]
             +SVerticalBox::Slot().AutoHeight().Padding(0,12,0,0)[SNew(STextBlock).Text(FText::FromString(TEXT("ARROWS  Navigate     ENTER  Select     ESC  Return    /    FIELD JOURNAL • SOLO"))).Font(Type("Regular",11,55)).ColorAndOpacity(Muted)]
            ]]]]]
        ];
}
void SWayfinderMenu::Compose()
{
    using namespace Wayfinder;
    ChapterScroll.Reset();
    ChangeStatus.Reset();
    SettingsKeys.Reset();
    if (Page==EFieldPage::FieldInventory||Page==EFieldPage::FieldCrafting){ComposeGameplayMaterials();return;}
    if (InSettings()) { ComposeSettings(); return; }
    if (Page==EFieldPage::Home && (!Session->Island() || !Session->Island()->FirstValley) && !FParse::Param(FCommandLine::Get(),TEXT("LegacyLanding")))
    {
        if (Session->FrontDoor) ComposeLanding();
        else
        {
#include "WayfinderII/PauseLayout.inl"
        }
        return;
    }
    if (Page==EFieldPage::Valleys && (Rows.Num()>=10 && Rows.Num()<=12)) { ComposeSpread(true); return; }
    if (Page==EFieldPage::Grimoire && Folio){ComposeJournal();return;}
    if (Page==EFieldPage::Journal && Folio && !FParse::Param(FCommandLine::Get(),TEXT("LegacyJournal")))
    { ComposeJournal(); return; }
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
            + SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(20)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(HUD->SlateSea).Padding(FMargin(16,8))
                [ SNew(STextBlock).Font(Type("Bold",13)).ColorAndOpacity(Ivory)
                    .Text_Lambda([Weak=Session->Lens]{
                        const auto* Lens=Weak.Get();
                        if (!Lens) return FText::GetEmpty();
                        FString Label=Lens->Angle ? FString::Printf(TEXT("%d°"),Lens->Angle) : FString(TEXT("Natural view"));
                        if (Lens->FocusMetres) Label+=FString::Printf(TEXT("     %d m     f/%.1f"),Lens->FocusMetres,Lens->Iris);
                        Label+=FString::Printf(TEXT("     %+.1f EV"),Lens->Compensation);
                        return FText::FromString(Label);
                    }) ] ]
        + SOverlay::Slot()[ SNew(SThirds).Visibility(Thirds ? EVisibility::HitTestInvisible : EVisibility::Collapsed) ]
            + SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom).Padding(15)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Center)
              [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Options.HighContrast ? FLinearColor::Black : HUD->SlateSea).Padding(FMargin(18,10))
                [ SNew(STextBlock).Font(Type("Regular",13)).ColorAndOpacity(Ivory)
                    .Text(FText::FromString(TEXT("Arrows / D-pad   Aim    PgUp / PgDn or RB / LB   Zoom    Space / X   Grid    Enter / A   Shoot    Esc / B   Back"))) ] ] ]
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
    if (Page==EFieldPage::KeepDisplay && PreviewHDR)
    {
        // Relative UI references. The live scene remains visible to the right.
        auto Steps=SNew(SHorizontalBox);
        for (float Y : {0.f,.001f,.003f,.007f,.015f,.04f,.18f,.5f,.75f,.9f,1.f})
            Steps->AddSlot().FillWidth(1.f)[SNew(SBorder).BorderImage(White)
                .BorderBackgroundColor(FLinearColor(Y,Y,Y)).Padding(0)[SNew(SBox).HeightOverride(38)]];
        Book->AddSlot().AutoHeight().Padding(0,6)[Steps];
        Book->AddSlot().AutoHeight().Padding(0,5)
            [SNew(STextBlock).Text(FText::FromString(TEXT("Black     /     Shadow steps     /     Gray     /     Interface white")))
                .ColorAndOpacity(Ivory).Font(Type("Regular",13))];
    }
    if (PreviewHDR && HDRDraft.HDR)
    {
        Book->AddSlot().AutoHeight().Padding(0,5)
            [SNew(STextBlock).WrapTextAt(440).Text(FText::FromString(FString::Printf(
                TEXT("At upper right, check black to 1 nit, then white to %d and highlights to %d nits. The final two rows step from 75 to 100%%. Look for separate steps."),HDRDraft.White,HDRDraft.Peak)))
                .ColorAndOpacity(Ivory).Font(Type("Regular",13))];
    }
    if (Page == EFieldPage::Write || Page == EFieldPage::OutfitName) ComposeEditor(Book);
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
        // The provenance browser contains long measured values. A natural-size
        // AutoWidth value can consume the entire row and give SScaleBox a
        // zero child scale (Slate text layout ensure). Reserve actual columns
        // and keep provenance text readable without layout scaling.
        const bool MaterialRow=Page==EFieldPage::MaterialPractice;
        const TSharedRef<SWidget> Label=SAssignNew(Name, STextBlock).Font(Type("Regular",MaterialRow ? 15 : 18))
            .Text(FText::FromString(Row.Label)).ColorAndOpacity(Row.Execute ? Ivory : Muted)
            .WrapTextAt(MaterialRow ? 192.f : 0.f).ToolTipText(FText::FromString(Row.Label));
        TSharedRef<SWidget> LabelCell=Label;
        if (!MaterialRow)
            LabelCell=SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                .HAlign(HAlign_Left)[Label];
        const TSharedRef<SWidget> Value=SAssignNew(ValueWidget, STextBlock).Font(Type("Regular",MaterialRow ? 12 : 13))
            .Text(FText::FromString(Row.Value)).ColorAndOpacity(Muted)
            .WrapTextAt(MaterialRow ? 172.f : 0.f).ToolTipText(FText::FromString(Row.Value));
        TSharedRef<SWidget> ValueCell=Value;
        if (MaterialRow)
            ValueCell=SNew(SBox).WidthOverride(178.f).VAlign(VAlign_Center)[Value];
        const bool Section=(Page==EFieldPage::Home && (Row.Label==TEXT("Settings") || Row.Label==TEXT("Journey Together"))) ||
            (Page==EFieldPage::Journal && Row.Label==TEXT("Save this spot"));
        Book->AddSlot().AutoHeight().Padding(0,Section ? 12.f : 0.f,0,0)
        [
            SNew(SBox).HeightOverride(MaterialRow ? 57.f : 47.f)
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
                        [ LabelCell ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(12,0,0,0).VAlign(VAlign_Center)
                        [ Arrow(-1) ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [ Page==EFieldPage::Wardrobe ? WardrobeSample(I) : SNullWidget::NullWidget ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [ ValueCell ]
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
    if (Folio)
    {
        const auto Navigation=Content;
        Content=SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(.40f*Scale)[ Navigation ]
            + SHorizontalBox::Slot().FillWidth(1.f-.40f*Scale).Padding(14,36,58,36)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                [ SNew(SBox).WidthOverride(640).HeightOverride(660)[ Folio.ToSharedRef() ] ] ];
    }
    else if (PrintImage && (Page==EFieldPage::Print || (Page==EFieldPage::Write && NoteFrom==EFieldPage::Print)))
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
        + SOverlay::Slot()[ SNew(SShading, Options.HighContrast ? FLinearColor::Black : HUD->SlateSea, PreviewHDR ? FMath::Min(Scale,.85f) : Scale, PrintImage.IsValid())
            .Visibility(EVisibility::HitTestInvisible) ]
        + SOverlay::Slot()[ Content ]
    ];
}

void SWayfinderMenu::ComposeJournal()
{
    using namespace Wayfinder;
    const WayfinderII::FFieldInk Ink(*Session);
    const auto Version=Generation;
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    Markers.Reset();
    Highlights.Reset();
    Names.Reset();
    Editor.Reset();
    auto Index=SNew(SVerticalBox);
    auto Entries=SNew(SVerticalBox);
    auto Points=[&](int Pt){ return FMath::RoundToInt(Pt*Ink.Scale); };
    Index->AddSlot().AutoHeight().Padding(8,0,0,4)
        [ SNew(STextBlock).Text(FText::FromString(TEXT("PRIVATE    /    ON THIS DEVICE")))
            .Font(Type("Bold",Points(10),125)).ColorAndOpacity(Ink.Brass) ];
    Index->AddSlot().AutoHeight().Padding(6,0,0,14)
        [ SNew(SScaleBox).HAlign(HAlign_Left).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [ SNew(STextBlock).Text(FText::FromString(Title)).Font(Type("Light",Points(29))).ColorAndOpacity(Ink.Ivory) ] ];
    for (int I=0;I<Rows.Num();++I)
    {
        if (I==WaymarksBegin && I<Rows.Num()-1)
            Entries->AddSlot().AutoHeight().Padding(8,14,0,6)
                [ SNew(STextBlock).Text(FText::FromString(TEXT("WAYMARKS    /    UTC")))
                    .Font(Type("Bold",Points(10),125)).ColorAndOpacity(Ink.Brass) ];
        const auto& Row=Rows[I];
        auto& Marker=Markers.AddDefaulted_GetRef();
        auto& Highlight=Highlights.AddDefaulted_GetRef();
        auto& Name=Names.AddDefaulted_GetRef();
        const bool Chapter=I<WaymarksBegin;
        Entries->AddSlot().AutoHeight()
        [ SNew(SBox).HeightOverride((Chapter ? 46.f : 36.f)*Ink.Scale)
            [ SNew(SButton).ButtonStyle(Flat).IsEnabled(!!Row.Execute).IsFocusable(false)
                .HAlign(HAlign_Fill).VAlign(VAlign_Fill).ContentPadding(0)
                .OnHovered_Lambda([this,I,Version]{ if (Generation==Version) FocusRow(I); })
                .OnClicked_Lambda([this,I,Version]{ if (Generation==Version) Choose(I); return FReply::Handled(); })
                [ SAssignNew(Highlight,SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent)
                    .Padding(FMargin(8,1)).VAlign(VAlign_Center)
                    [ SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                            [ SNew(SBox).WidthOverride(24)
                                [ SAssignNew(Marker,STextBlock).Font(Type("Regular",Points(10))).ColorAndOpacity(Ink.Brass) ] ]
                        + SHorizontalBox::Slot().VAlign(VAlign_Center)
                            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                                .HAlign(HAlign_Left)[ SAssignNew(Name,STextBlock).Text(FText::FromString(Row.Label))
                                    .Font(Type("Regular",Points(Chapter ? 17 : 14))).ColorAndOpacity(Ink.Ivory) ] ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                            [ SNew(STextBlock).Font(Type("Regular",Points(12))).ColorAndOpacity(Ink.Mist)
                                .Text(FText::FromString(Chapter ? FString() : Row.Value)) ]
                    ] ] ] ];
    }
    Index->AddSlot().FillHeight(1)
        [ SAssignNew(ChapterScroll,SScrollBox) + SScrollBox::Slot()[ Entries ] ];
    Index->AddSlot().AutoHeight().Padding(8,10,0,5)
        [ SNew(SBox).MinDesiredHeight(66)
            [ SAssignNew(Description,STextBlock).Font(Type("Regular",Points(13))).WrapTextAt(390)
                .Text(FText::FromString(Detail)).ColorAndOpacity(Ink.Mist) ] ];
    Index->AddSlot().AutoHeight().Padding(8,0)
        [ SNew(STextBlock).Font(Type("Regular",Points(11))).ColorAndOpacity(Ink.Brass)
            .Text(FText::FromString(TEXT("↑ ↓   Move       Enter / A   Open       Esc / B   Back"))) ];
    ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
            [ SNew(SBox).WidthOverride(1170).HeightOverride(828.f).VAlign(VAlign_Center)
                .Padding(FMargin(32,18))
                [ SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().FillWidth(.43f)
                        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep).Padding(28)[ Index ] ]
                    + SHorizontalBox::Slot().FillWidth(.57f)
                        [ SNew(SBox).MinDesiredHeight(644)[ Folio.ToSharedRef() ] ]
                ] ] ];
}

void SWayfinderMenu::ComposeLanding()
{
    using namespace Wayfinder;
    const WayfinderII::FFieldInk Ink(*Session);
    const bool Start=Session->FrontDoor;
    const bool Paused=Session->PC->IsPaused();
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto* Flat=&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    const auto Version=Generation;
    Markers.Reset();
    Highlights.Reset();
    Names.Reset();
    Editor.Reset();
    auto Main=SNew(SVerticalBox);
    if (Start)
    {
        Main->AddSlot().AutoHeight().HAlign(HAlign_Left)
            [ SNew(WayfinderII::SHeadland,Ink.Brass) ];
        Main->AddSlot().AutoHeight().Padding(0,8,0,32)
            [ SNew(STextBlock).Font(Type("Light",38,-8)).LineHeightPercentage(.97f)
                .Text(FText::FromString(TEXT("The Unwritten\nLands"))).ColorAndOpacity(Ink.Ivory) ];
    }
    else
    {
        Main->AddSlot().AutoHeight().Padding(12,0,0,15)
            [ SNew(STextBlock).Font(Type("Light",26)).ColorAndOpacity(Ink.Ivory)
                .Text(FText::FromString(Paused ? TEXT("Paused") : TEXT("In the field"))) ];
    }
    for (int I=0;I<Rows.Num();++I)
    {
        auto& Marker=Markers.AddDefaulted_GetRef();
        auto& Highlight=Highlights.AddDefaulted_GetRef();
        auto& Name=Names.AddDefaulted_GetRef();
        const auto& Row=Rows[I];
        Main->AddSlot().AutoHeight()
        [ SNew(SBox).HeightOverride(Start ? 45 : 40).Visibility(Row.Execute ? EVisibility::Visible : EVisibility::Collapsed)
            [ SNew(SButton).ButtonStyle(Flat).IsFocusable(false).HAlign(HAlign_Fill).VAlign(VAlign_Fill).ContentPadding(0)
                .OnHovered_Lambda([this,I,Version]{ if (Generation==Version) FocusRow(I); })
                .OnClicked_Lambda([this,I,Version]{ if (Generation==Version) Choose(I); return FReply::Handled(); })
                [ SAssignNew(Highlight,SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent)
                    .VAlign(VAlign_Center).Padding(FMargin(12,0,16,0))
                    [ SNew(SHorizontalBox)
                        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [ SNew(SBox).WidthOverride(23)[ SAssignNew(Marker,STextBlock).Font(Type("Regular",9)).ColorAndOpacity(Ink.Brass) ] ]
                        +SHorizontalBox::Slot().VAlign(VAlign_Center)
                        [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
                            [ SAssignNew(Name,STextBlock).Font(Type(I==0 ? "Bold" : "Regular",Start ? 17 : 15))
                                .Text(FText::FromString(Row.Label)).ColorAndOpacity(Ink.Ivory) ] ]
                    ] ] ] ];
    }
    Main->AddSlot().AutoHeight().Padding(12,16,4,0)
        [ SNew(SBox).HeightOverride(82)
            [ SAssignNew(Description,STextBlock).Font(Type("Regular",12)).WrapTextAt(Start ? 378 : 335)
                .Text(FText::FromString(Detail)).ColorAndOpacity(Ink.Mist) ] ];
    Main->AddSlot().AutoHeight().Padding(12,0)
        [ SNew(STextBlock).Font(Type("Regular",11)).ColorAndOpacity(Ink.Brass)
            .Text(FText::FromString(TEXT("Enter / A    Select      Esc / B    Back"))) ];
    TSharedRef<SWidget> Content=Main;
    if (!Start) Content=SNew(SBorder).BorderImage(White).BorderBackgroundColor(Ink.Deep.CopyWithNewOpacity(
        ReadingOptions().HighContrast ? 1.f : .94f)).Padding(FMargin(14,22))[ Main ];
    ChildSlot.Padding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
        [ SNew(SOverlay)
            +SOverlay::Slot()
                [ SNew(SShading,Ink.Deep,Ink.Scale,false)
                    .Visibility(Start ? EVisibility::HitTestInvisible : EVisibility::Collapsed) ]
            +SOverlay::Slot().Padding(26)
                [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Left).VAlign(VAlign_Center)
                    [ SNew(SBox).WidthOverride(Start ? 470 : 421).MinDesiredHeight((Start ? 850.f : 800.f)/Ink.Scale)
                        .Padding(FMargin(Start ? 45 : 14,5,5,5)).VAlign(VAlign_Center)[ Content ] ] ]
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
    const FString SectionLabel=Page==EFieldPage::Developer
        ? FString::Printf(TEXT("DEVELOPER     /     %s"), Genesis::RunningBuild::Revision)
        : Overview ? TEXT("OVERVIEW") : Sections[Active].Label.ToUpper();
#if UE_BUILD_DEVELOPMENT
    if (Page==EFieldPage::Developer && FApp::IsUnattended() &&
        FParse::Param(FCommandLine::Get(),TEXT("BookRoute")))
    {
        UE_LOG(LogTemp,Display,TEXT("GENESIS_DEVELOPER heading=%s caption=%s"),*Heading,*SectionLabel);
    }
#endif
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
        const TCHAR* GraphicsNames[]={TEXT("Scene"),TEXT("Detail"),TEXT("Light"),TEXT("Air"),TEXT("Image")};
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

#include "WayfinderII/FieldSpread.inl"
