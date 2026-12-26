#include "WayfinderMenu.h"
#include "../LanternHollow.h"
#include "../WildwoodStudio/StudioRoute.h"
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
#include "Layout/Clipping.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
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
// Paper reveal uses real clipping rather than shrinking or blurring the UI.
class SFieldUnroll final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SFieldUnroll){} SLATE_DEFAULT_SLOT(FArguments,Content) SLATE_END_ARGS()
    void Construct(const FArguments& Args,bool Animate,bool InFromRight){
        FromRight=InFromRight;Start=FPlatformTime::Seconds();Opening=Animate;
        ChildSlot[Args._Content.Widget];
        if(Opening)RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateSP(this,&SFieldUnroll::Advance));
    }
    EActiveTimerReturnType Advance(double,float){
        Invalidate(EInvalidateWidgetReason::Paint);
        if(FPlatformTime::Seconds()-Start>=.75){Opening=false;return EActiveTimerReturnType::Stop;}
        return EActiveTimerReturnType::Continue;
    }
    int32 OnPaint(const FPaintArgs& A,const FGeometry& G,const FSlateRect& Cull,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled)const override{
        if(!Opening)return SCompoundWidget::OnPaint(A,G,Cull,Out,Layer,Style,Enabled);
        const float T=FMath::Clamp(float((FPlatformTime::Seconds()-Start)/.75),0.f,1.f);
        const float F=1.f-FMath::Pow(1.f-T,3.f);
        const FVector2D Size=G.GetLocalSize();
        const float Edge=FromRight?float(Size.X)*(1.f-F):float(Size.X)*F;
        const FVector2D Min=G.LocalToAbsolute(FVector2D(FromRight?Edge:0,0));
        const FVector2D Max=G.LocalToAbsolute(FVector2D(FromRight?Size.X:Edge,Size.Y));
        Out.PushClip(FSlateClippingZone(FSlateRect(Min.X,Min.Y,Max.X,Max.Y)));
        const int32 Top=SCompoundWidget::OnPaint(A,G,Cull,Out,Layer,Style,Enabled);
        // Rolled leading edge: a shaded cylindrical paper curl which narrows
        // as the sheet settles; it travels with the actual revealing edge.
        const float W=FMath::Min(float(Size.X)*F,28.f*(1.f-T));
        const float X=FromRight?Edge:Edge-W;
        if(W>1.f){
            TArray<FSlateGradientStop> Stops;
            Stops.Emplace(FVector2f(0,0),FLinearColor(.23f,.105f,.035f,.82f));
            Stops.Emplace(FVector2f(W*.42f,0),FLinearColor(.96f,.78f,.48f,.95f));
            Stops.Emplace(FVector2f(W,0),FLinearColor(.42f,.23f,.085f,.72f));
            FSlateDrawElement::MakeGradient(Out,Top+1,G.ToPaintGeometry(FVector2f(W,float(Size.Y)),FSlateLayoutTransform(FVector2f(X,0))),MoveTemp(Stops),Orient_Vertical);
        }
        Out.PopClip();return Top+1;
    }
private: double Start=0.;bool Opening=false,FromRight=false;
};

FSlateFontInfo MaterialFont(FName Face,int32 Points,int32 Tracking,bool Contrast){
    if(Contrast)return Wayfinder::Type(Face,Points,Tracking);
    const FString Path=FPaths::ProjectContentDir()/TEXT("WayfinderFonts")/(Tracking>50?TEXT("Caveat.ttf"):TEXT("IMFellEnglish.ttf"));
    if(!IFileManager::Get().FileExists(*Path))return Wayfinder::Type(Face,Points,Tracking);
    FSlateFontInfo Font(Path,Points);Font.LetterSpacing=Tracking>50?0:Tracking;return Font;
}

class SFieldMaterialIcon final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SFieldMaterialIcon){} SLATE_END_ARGS()
    void Construct(const FArguments&,int32 InKind,FLinearColor InInk,bool Animate=false){
        Kind=InKind;Ink=InInk;Drawing=Animate;Started=FPlatformTime::Seconds();
        if(Drawing)RegisterActiveTimer(0.f,FWidgetActiveTimerDelegate::CreateSP(this,&SFieldMaterialIcon::Advance));
    }
    EActiveTimerReturnType Advance(double,float){
        Invalidate(EInvalidateWidgetReason::Paint);
        if(FPlatformTime::Seconds()-Started>=1.22){Drawing=false;return EActiveTimerReturnType::Stop;}
        return EActiveTimerReturnType::Continue;
    }
    FVector2D ComputeDesiredSize(float) const override{return FVector2D(74,55);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool) const override
    {
        const FVector2f Scale=FVector2f(G.GetLocalSize())/FVector2f(74,55);
        int32 Stroke=0;
        const float Progress=Drawing?FMath::Clamp(float((FPlatformTime::Seconds()-Started-.16)/1.06),0.f,1.f):1.f;
        const int32 Total=Kind==0?15:Kind==1?31:30;
        const auto Draw=[&](TArray<FVector2f> Points,float Width,float A){
            const float Fraction=Progress>=1.f?1.f:FMath::Clamp(Progress*Total-Stroke++,0.f,1.f);
            if(Fraction<=0||Points.Num()<2)return;
            const float Reach=Fraction*(Points.Num()-1);const int32 End=FMath::Min(Points.Num()-1,FMath::FloorToInt(Reach));
            if(End<Points.Num()-1){const auto Tip=FMath::Lerp(Points[End],Points[End+1],Reach-End);Points.SetNum(End+1);Points.Add(Tip);}
            auto Tone=Ink*Style.GetColorAndOpacityTint();Tone.A*=A;
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Tone,true,Width);
        };
        const auto Line=[&](std::initializer_list<FVector2f> P,float Width=1.7f,float A=1.f){
            TArray<FVector2f> Points;for(auto V:P)Points.Add(V*Scale);Draw(MoveTemp(Points),Width,A);
        };
        if(Kind==0){
            Line({{12,46},{29,34},{43,19},{59,9}},3);
            Line({{29,34},{18,19},{11,15}},1.8f);Line({{43,19},{50,29},{63,32}},1.8f);Line({{47,15},{37,5}},1.3f);
            Line({{9,49},{27,49},{45,49},{64,49}},1,.3f);
            Line({{13,44},{28,32},{43,17},{58,8}},.8f,.65f);
            for(int I=0;I<8;++I){const float X=17.f+I*5.2f,Y=42.f-I*3.8f;Line({{X-2,Y-2},{X+2,Y+1}},.7f,.66f);}
            Line({{40,23},{49,35},{53,37}},.8f,.55f);Line({{16,45},{12,48},{10,43},{16,45}},1,.7f);
        }else if(Kind==1){
            for(int I=0;I<5;++I){const float Y=12.f+I*6.f;Line({{9,Y+3},{20,Y},{35,Y+5},{51,Y-1},{65,Y+2}},1.5f);}
            Line({{32,9},{40,9},{40,43},{32,43},{32,9}},2);
            for(int I=0;I<12;++I){const float X=11.f+I*4.4f;Line({{X,13},{X+4,18}},.6f,.65f);Line({{X,32},{X+4,37}},.6f,.65f);}
            Line({{33,12},{39,17},{33,22},{39,27},{33,32},{39,37}},1,.85f);
        }else{
            TArray<FVector2f> Ring;for(int I=0;I<=32;++I){float A=2.f*PI*I/32.f;Ring.Add(FVector2f(37+26*FMath::Cos(A),14+8*FMath::Sin(A))*Scale);}
            Draw(MoveTemp(Ring),2,1.f);
            Line({{11,14},{17,43},{25,48},{49,48},{57,43},{63,14}},2);
            for(int I=0;I<5;++I){float Y=22.f+I*5.f;Line({{13.f+I,Y},{61.f-I,Y}},1,.75f);}
            for(int I=0;I<5;++I){float X=19.f+I*9.f;Line({{X,20},{X+2,47}},1,.75f);}
            for(int I=0;I<8;++I){const float X=17.f+I*5.2f;Line({{X,28},{X+4,33}},.6f,.58f);Line({{X+2,38},{X+6,43}},.6f,.58f);}
            Line({{14,18},{17,9},{24,3},{37,0.5f},{50,3},{57,9},{60,18}},1.4f,.86f);
        }
        return Layer;
    }
private:int32 Kind=0;FLinearColor Ink;double Started=0.;bool Drawing=false;
};
}

namespace {
// A quiet, hand-drafted paper spread. Deterministic ink flecks and deckled
// outlines are drawn as Slate elements; no imported assets or scene captures.
class SMaterialFolio final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SMaterialFolio){} SLATE_END_ARGS()
    void Construct(const FArguments&,bool InContrast,float InGutter){Contrast=InContrast;Gutter=InGutter;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float) const override{return FVector2D::ZeroVector;}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const FVector2f S(G.GetLocalSize());
        const auto C=[](int R,int Gr,int B){return FLinearColor::FromSRGBColor(FColor(R,Gr,B));};
        const auto Line=[&](TArray<FVector2f> P,FLinearColor Shade,float W=1.f){
            FSlateDrawElement::MakeLines(Out,Layer+1,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Shade,true,W);
        };
        const float Mid=S.X*Gutter;
        TArray<FSlateGradientStop> Stops;
        auto Stop=[&](float X,FLinearColor Color){Stops.Emplace(FVector2f(X,0),Contrast?FLinearColor::Black:Color);};
        Stop(0,C(169,127,79));Stop(13,C(226,197,146));Stop(49,C(243,223,180));
        if(Gutter>0.f){Stop(Mid-30,C(239,215,168));Stop(Mid-3,C(182,142,91));Stop(Mid+3,C(186,145,93));Stop(Mid+30,C(240,216,171));}Stop(S.X-49,C(243,223,180));Stop(S.X-13,C(226,197,146));Stop(S.X,C(169,127,79));
        FSlateDrawElement::MakeGradient(Out,Layer,G.ToPaintGeometry(),MoveTemp(Stops),Orient_Vertical);
        const auto Ink=Contrast?FLinearColor::White:C(94,63,34);
        for(int32 I=0;I<(Gutter>0.f?2:1);++I){
            const float L=I?Mid+18.f:13.f,R=I||Gutter<=0.f?S.X-13.f:Mid-18.f;
            Line({{L,14},{R,14},{R,S.Y-14},{L,S.Y-14},{L,14}},Ink.CopyWithNewOpacity(.50f));
            Line({{L+4,19},{R-4,19},{R-4,S.Y-19},{L+4,S.Y-19},{L+4,19}},Ink.CopyWithNewOpacity(.18f));
            for(int32 J=0;J<4;++J){
                const float X=J%2?R-10:L+10,Y=J/2?S.Y-24:24;
                const float D=J%2?-1.f:1.f,E=J/2?-1.f:1.f;
                Line({{X,Y+E*14},{X,Y},{X+D*14,Y}},Ink.CopyWithNewOpacity(.8f),1.5f);
                Line({{X+D*4,Y+E*4},{X+D*10,Y+E*4},{X+D*4,Y+E*10},{X+D*4,Y+E*4}},Ink.CopyWithNewOpacity(.55f));
            }
        }
        if(!Contrast){
            uint32 Seed=0x9876543;
            for(int32 I=0;I<220;++I){
                Seed=1664525u*Seed+1013904223u;const float X=24.f+float(Seed%10000)/10000.f*(S.X-48);
                Seed=1664525u*Seed+1013904223u;const float Y=24.f+float(Seed%10000)/10000.f*(S.Y-48);
                Line({{X,Y},{X+float(2+Seed%5),Y+.6f}},Ink.CopyWithNewOpacity(.045f));
            }
        }
        return Layer+1;
    }
private:bool Contrast=false;float Gutter=.64f;
};
}

void SWayfinderMenu::ComposeGameplayMaterials()
{
    using namespace Wayfinder;
    const bool Craft=Page==EFieldPage::FieldCrafting;
    const auto* HUD=Session->HUD.Get();if(!HUD)return;
    const auto& Options=ReadingOptions();
    const bool Contrast=Options.HighContrast;
    const bool Animate=GameplayOpening&&!Options.ReducedMotion;
    const auto Tone=[](int R,int G,int B){return FLinearColor::FromSRGBColor(FColor(R,G,B));};
    const FLinearColor Ink=Contrast?FLinearColor::White:Tone(55,37,23);
    const FLinearColor Accent=Contrast?Tone(255,220,119):Tone(119,63,29);
    const FLinearColor Muted=Contrast?Ink:Tone(101,78,49);
    const FLinearColor Rule=Accent.CopyWithNewOpacity(.40f);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto& Flat=FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
    const uint32 Version=Generation;
    const float Zoom=FMath::Clamp(Options.Scale*.01f,.90f,1.30f);
    const FVector2D OpenCursor=FSlateApplication::Get().GetCursorPos();
    ChapterScroll.Reset();SettingsKeys.Reset();ChangeStatus.Reset();Description.Reset();
    Highlights.Reset();Markers.Reset();Names.Reset();
    Highlights.SetNum(Rows.Num());Markers.SetNum(Rows.Num());Names.SetNum(Rows.Num());
    const auto Text=[&](const FString& S,int32 Size,FLinearColor Color,FName Face=FName("Regular"),int32 Tracking=0){
        return SNew(STextBlock).Text(FText::FromString(S)).Font(MaterialFont(Face,FMath::RoundToInt(Size*Zoom),Tracking,Contrast)).ColorAndOpacity(Color).AutoWrapText(true);
    };
    const auto Hairline=[&](){return SNew(SBox).HeightOverride(1)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Rule).Padding(0)];};
    const auto Action=[&](int32 I,bool Tile,bool Primary=false)->TSharedRef<SWidget>{
        const auto& R=Rows[I];
        const bool Ready=bool(R.Execute);
        const int32 Kind=R.Label.StartsWith(TEXT("Twig"))?0:R.Label.StartsWith(TEXT("Fiber"))?1:2;
        const bool Selected=R.Value.Contains(TEXT("Selected"))&&!R.Value.Contains(TEXT("Unselected"));
        const auto Color=Ready?Ink:Muted;
        const auto Fill=Contrast?FLinearColor::Black:Selected?Tone(217,186,125):Primary&&Ready?Tone(225,190,126):Tone(244,224,181).CopyWithNewOpacity(Tile?.55f:.14f);
        auto Body=SNew(SVerticalBox);
        if(Tile){
            Body->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,1,0,0)[SNew(SBox).HeightOverride(Craft&&Kind==2?128:72).WidthOverride(Craft&&Kind==2?168:100)[SNew(SFieldMaterialIcon,Kind,Ink,Animate)]];
        }
        auto TitleLine=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1)[SAssignNew(Names[I],STextBlock).Text(FText::FromString(R.Label)).Font(MaterialFont("Bold",FMath::RoundToInt((Tile?16:17)*Zoom),0,Contrast)).ColorAndOpacity(Color).AutoWrapText(true)]
            +SHorizontalBox::Slot().AutoWidth().Padding(4,0)[SAssignNew(Markers[I],STextBlock).Font(Type("Bold",11)).ColorAndOpacity(Accent)];
        Body->AddSlot().AutoHeight().Padding(0,3)[TitleLine];
        if(!R.Value.IsEmpty())Body->AddSlot().AutoHeight()[Text(R.Value,11,Muted)];
        return SNew(SBorder).BorderImage(White).BorderBackgroundColor(Tile?Rule:Primary?Accent:Rule.CopyWithNewOpacity(.14f)).Padding(Tile||Primary?1:0)
            [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Fill).Padding(0)
             [SNew(SButton).ButtonStyle(&Flat).IsFocusable(false).ContentPadding(0).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
              .IsEnabled(Ready).OnHovered_Lambda([this,I,Version,OpenCursor]{if(Generation==Version&&!FSlateApplication::Get().GetCursorPos().Equals(OpenCursor,1.))FocusRow(I);})
              .OnClicked_Lambda([this,I,Version]{if(Generation==Version)Choose(I);return FReply::Handled();})
              [SAssignNew(Highlights[I],SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent).Padding(Tile?9:6)[Body]]]];
    };
    const auto Find=[&](const TCHAR* Name){return Rows.IndexOfByPredicate([&](const FFieldRow& R){return R.Label==Name;});};
    if(Craft&&GameplayTileStart!=INDEX_NONE){
        auto Leaf=SNew(SVerticalBox);
        const int32 Pack=Find(TEXT("Open field inventory")),Exit=Find(TEXT("Return to exploration"));
        Leaf->AddSlot().AutoHeight()[Text(TEXT("ARTISAN   /   FIELD CRAFT"),12,Accent,"Bold",160)];
        Leaf->AddSlot().AutoHeight().Padding(0,3,0,4)[Text(TEXT("Woven basket"),33,Ink,"Light",-12)];
        Leaf->AddSlot().AutoHeight().Padding(0,5)[Hairline()];
        for(int32 I=0;I<GameplayTileStart;++I)if(I!=Pack)
            Leaf->AddSlot().AutoHeight().Padding(0,3)[Action(I,false,!!Rows[I].Execute)];
        Leaf->AddSlot().AutoHeight().Padding(0,9,0,4)[Text(TEXT("01   Ingredients"),17,Ink,"Bold")];
        const auto Recipe=SNew(SHorizontalBox);
        for(int32 I=GameplayTileStart;I<FMath::Min(GameplayTileEnd,GameplayTileStart+3);++I)
            Recipe->AddSlot().FillWidth(1).Padding(0,0,5,0)[SNew(SBox).HeightOverride(138)[Action(I,true)]];
        Leaf->AddSlot().AutoHeight()[Recipe];
        if(Pack!=INDEX_NONE)Leaf->AddSlot().AutoHeight().Padding(0,5)[Action(Pack,false)];
        Leaf->AddSlot().AutoHeight().Padding(0,6)[Hairline()];
        Leaf->AddSlot().AutoHeight()[Text(TEXT("02   Weave and finish"),17,Ink,"Bold")];
        const int32 Output=GameplayTileStart+3;
        if(Output<GameplayTileEnd){
            // The illustration is the output plate, not a command. Lay its
            // recipe beside the actual material slots and keep world visible.
            const auto& R=Rows[Output];
            Leaf->AddSlot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
              +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(137).HeightOverride(92)[SNew(SFieldMaterialIcon,2,Ink,Animate)]]
              +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(14,0)
               [SAssignNew(Highlights[Output],SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Transparent).Padding(0)
                 [SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[SAssignNew(Names[Output],STextBlock).Font(MaterialFont("Bold",20,0,Contrast)).ColorAndOpacity(Ink).Text(FText::FromString(TEXT("One woven basket")))]
                  +SVerticalBox::Slot().AutoHeight()[SAssignNew(Markers[Output],STextBlock).ColorAndOpacity(Accent)]
                  +SVerticalBox::Slot().AutoHeight()[Text(R.Value,13,Muted)]
                  +SVerticalBox::Slot().AutoHeight()[Text(TEXT("Exact material origins retained"),12,Muted)]]]];
        }
        for(int32 I=GameplayTileEnd;I<Rows.Num();++I)if(I!=Exit)
            Leaf->AddSlot().AutoHeight().Padding(0,3)[Action(I,false,Rows[I].Label.StartsWith(TEXT("Weave ")))];
        Leaf->AddSlot().AutoHeight().Padding(0,4)[SAssignNew(Description,STextBlock).Text(FText::FromString(Detail)).Font(MaterialFont("Regular",13,0,Contrast)).ColorAndOpacity(Muted).AutoWrapText(true)];
        if(Exit!=INDEX_NONE)Leaf->AddSlot().AutoHeight().Padding(0,4)[Action(Exit,false)];
        ChildSlot[
            SNew(SOverlay)
            // No opaque fullscreen backdrop: the actual bench and landscape
            // remain visible alongside the recipe. All input stays in menu.
            +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(18)
             [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
              [SNew(SBox).WidthOverride(680).HeightOverride(820)
               [SNew(SFieldUnroll,Animate,true)[SNew(SOverlay)+SOverlay::Slot()[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Tone(68,41,25)).Padding(0)]
                +SOverlay::Slot().Padding(6)[SNew(SOverlay)
                  +SOverlay::Slot()[SNew(SMaterialFolio,Contrast,0.f).Visibility(EVisibility::HitTestInvisible)]
                  +SOverlay::Slot().Padding(29,25)[SAssignNew(ChapterScroll,SScrollBox)+SScrollBox::Slot()[Leaf]]]]]]]
            +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(22)
             [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Tone(28,23,17).CopyWithNewOpacity(.9f)).Padding(10,6)
               [Text(TEXT("ESC / B   Return to the field"),12,FLinearColor::White,"Bold")]]
        ];
        return;
    }
    const auto Left=SNew(SVerticalBox);const auto Right=SNew(SVerticalBox);
    auto Heading=[&](TSharedRef<SVerticalBox> PageBox,const FString& Overline,const FString& TitleText){
        PageBox->AddSlot().AutoHeight()[Text(Overline,12,Accent,"Bold",160)];
        PageBox->AddSlot().AutoHeight().Padding(0,3,0,5)[Text(TitleText,35,Ink,"Light",-12)];
        PageBox->AddSlot().AutoHeight().Padding(0,0,0,12)[Hairline()];
    };
    Heading(Left,Craft?TEXT("ARTISAN   /   WORKSHOP"):TEXT("QUARTERMASTER   /   FIELD PACK"),Craft?TEXT("Weaving a basket"):TEXT("My field inventory"));
    Heading(Right,Craft?TEXT("PLATE  01   /   FIELD CRAFT"):TEXT("FIELD NOTES   /   MATERIAL RECORD"),Craft?TEXT("Woven basket"):TEXT("Item in hand"));
    if(GameplayTileStart==INDEX_NONE){
        Left->AddSlot().AutoHeight()[Text(Detail,18,Ink)];
        for(int32 I=0;I<Rows.Num();++I)Left->AddSlot().AutoHeight()[Action(I,false)];
    }else{
        // Keep the existing keyboard/controller choice row, but show real,
        // directly selectable bookmark tabs for the three pack compartments.
        const int32 Section=Find(TEXT("Pack section")),PageRow=Find(TEXT("Pack page"));
        const TCHAR* Tabs[]={TEXT("TWIGS"),TEXT("FIBERS"),TEXT("BASKETS")};
        auto TabStrip=SNew(SHorizontalBox);
        for(int32 K=0;K<3;++K){
            const bool Active=GameplayMaterialCategory==K;
            TabStrip->AddSlot().FillWidth(1).Padding(0,0,5,0)[SNew(SButton).ButtonStyle(&Flat).IsFocusable(false).ContentPadding(0)
                .OnClicked_Lambda([this,K,Version]{if(Generation==Version){GameplayMaterialCategory=K;GameplayMaterialPage=0;Show(Page,0);}return FReply::Handled();})
                [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Contrast?FLinearColor::Black:Active?Tone(196,157,97):Tone(229,204,155)).Padding(5)
                  [SNew(SHorizontalBox)+SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(35).HeightOverride(27)[SNew(SFieldMaterialIcon,K,Ink)]]+SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Text(Tabs[K],13,Ink,"Bold",80)]]]];
        }
        Left->AddSlot().AutoHeight().Padding(0,0,0,8)[TabStrip];
        auto Grid=SNew(SUniformGridPanel).SlotPadding(FMargin(4)).MinDesiredSlotWidth(112).MinDesiredSlotHeight(134);
        for(int32 I=GameplayTileStart;I<GameplayTileEnd;++I){const int32 J=I-GameplayTileStart;Grid->AddSlot(J%4,J/4)[Action(I,true)];}
        if(GameplayTileStart==GameplayTileEnd)Left->AddSlot().FillHeight(1).VAlign(VAlign_Center)[Text(TEXT("This compartment is empty."),20,Muted)];
        else Left->AddSlot().AutoHeight()[Grid];
        auto Pager=SNew(SHorizontalBox);
        if(Section!=INDEX_NONE)Pager->AddSlot().FillWidth(.45f)[Action(Section,false)];
        if(PageRow!=INDEX_NONE){
            const auto Turn=[&](int32 D,const TCHAR* Label){return SNew(SButton).ButtonStyle(&Flat).IsFocusable(false)
                .OnClicked_Lambda([this,PageRow,D,Version]{if(Generation==Version&&Rows.IsValidIndex(PageRow)&&Rows[PageRow].Change){auto Change=Rows[PageRow].Change;Change(D);}return FReply::Handled();})[Text(Label,21,Accent,"Bold")];};
            Pager->AddSlot().AutoWidth().VAlign(VAlign_Center)[Turn(-1,TEXT("<"))];
            Pager->AddSlot().FillWidth(.55f)[Action(PageRow,false)];
            Pager->AddSlot().AutoWidth().VAlign(VAlign_Center)[Turn(1,TEXT(">"))];
        }
        Left->AddSlot().AutoHeight().Padding(0,6)[Pager];
        Right->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,6)[SNew(SBox).WidthOverride(188).HeightOverride(128)[SNew(SFieldMaterialIcon,GameplayMaterialCategory,Ink,Animate)]];
        Right->AddSlot().AutoHeight().Padding(2,3)[Text(GameplaySelection,14,Ink)];
        Right->AddSlot().AutoHeight().Padding(0,7)[Hairline()];
    }
    // Independent gameplay actions are ink stamps on the page, not a settings
    // list. No mutation is introduced here: the existing authorized row is used.
    if(GameplayTileStart!=INDEX_NONE){
        auto Actions=SNew(SVerticalBox);
        for(int32 I=GameplayTileEnd;I<Rows.Num();++I){
            const auto& R=Rows[I];
            if(R.Label==TEXT("Return to exploration"))continue;
            const bool Hero=R.Label.StartsWith(TEXT("Weave "))||R.Label==TEXT("Open crafting")||R.Label==TEXT("Place new supply bank")||R.Label==TEXT("Display selected object in world");
            Actions->AddSlot().AutoHeight().Padding(0,2)[Action(I,false,Hero)];
        }
        Right->AddSlot().FillHeight(1).Padding(0,4,0,0)[SNew(SScrollBox)+SScrollBox::Slot()[Actions]];
    }
    Left->AddSlot().AutoHeight().Padding(0,5)[Text(GameplaySummary,11,Accent,"Bold",65)];

    Right->AddSlot().AutoHeight().Padding(0,4)[SAssignNew(Description,STextBlock).Text(FText::FromString(Detail)).Font(MaterialFont("Regular",13,0,Contrast)).ColorAndOpacity(Muted).AutoWrapText(true)];
    const int32 Exit=Find(TEXT("Return to exploration"));
    if(Exit!=INDEX_NONE)Right->AddSlot().AutoHeight().Padding(0,5)[Action(Exit,false)];
    const auto Pages=SNew(SHorizontalBox)
        +SHorizontalBox::Slot().FillWidth(.64f).Padding(32,25,29,20)[SNew(SScrollBox)+SScrollBox::Slot()[Left]]
        +SHorizontalBox::Slot().FillWidth(.36f).Padding(29,25,32,20)[Right];
    ChildSlot[
        SNew(SOverlay)
        +SOverlay::Slot()[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(.015f,.011f,.006f,.40f)).Padding(0).Visibility(EVisibility::HitTestInvisible)]
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(24)
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
         [SNew(SBox).WidthOverride(1320).HeightOverride(770)
          [SNew(SFieldUnroll,Animate,false)[SNew(SOverlay)
           +SOverlay::Slot()[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Tone(68,41,25)).Padding(0)]
           +SOverlay::Slot().Padding(7,6,7,9)[SNew(SOverlay)
              +SOverlay::Slot()[SNew(SMaterialFolio,Contrast,.64f).Visibility(EVisibility::HitTestInvisible)]
              +SOverlay::Slot()[Pages]]]]]]
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,18)
         [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Tone(28,23,17).CopyWithNewOpacity(.92f)).Padding(12,7)
           [Text(TEXT("ARROWS / D-PAD   Browse       ENTER / A   Select       ESC / B   Return"),11,FLinearColor::White,"Bold",45)]]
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
    if (Page==EFieldPage::Home && !WildwoodStudio::Visiting(Session->PC->GetWorld()) && !LanternHollow::Visiting(Session->PC->GetWorld()) && (!Session->Island() || (!Session->Island()->FirstValley && !Session->Island()->LanternComparison)) && !FParse::Param(FCommandLine::Get(),TEXT("LegacyLanding")))
    {
        if (Session->FrontDoor) ComposeLanding();
        else
        {
#include "WayfinderII/PauseLayout.inl"
        }
        return;
    }
    if (Page==EFieldPage::Valleys && (Rows.Num()>=10 && Rows.Num()<=14)) { ComposeSpread(true); return; }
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
        const bool HanamiOwnerRow=Page==EFieldPage::Valleys&&WildwoodStudio::HanamiPreview04Owner()&&Row.Label==TEXT("Hanami");
        const TSharedRef<SWidget> Label=SAssignNew(Name, STextBlock).Font(Type(HanamiOwnerRow ? "Bold" : "Regular",MaterialRow ? 15 : 18))
            .Text(FText::FromString(Row.Label)).ColorAndOpacity(Row.Execute ? Ivory : Muted)
            .WrapTextAt(MaterialRow ? 192.f : 0.f).AutoWrapText(HanamiOwnerRow).ToolTipText(FText::FromString(Row.Label));
        TSharedRef<SWidget> LabelCell=Label;
        if (!MaterialRow&&!HanamiOwnerRow)
            LabelCell=SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                .HAlign(HAlign_Left)[Label];
        const TSharedRef<SWidget> Value=SAssignNew(ValueWidget, STextBlock).Font(Type("Regular",MaterialRow ? 12 : 13))
            .Text(FText::FromString(Row.Value)).ColorAndOpacity(Muted)
            .WrapTextAt(MaterialRow ? 172.f : 0.f).AutoWrapText(HanamiOwnerRow).ToolTipText(FText::FromString(Row.Value));
        TSharedRef<SWidget> ValueCell=Value;
        if (MaterialRow)
            ValueCell=SNew(SBox).WidthOverride(178.f).VAlign(VAlign_Center)[Value];
        if(HanamiOwnerRow){
            // Full row width, normal readable title, secondary descriptor in
            // its own line. No per-label scale box or competing AutoWidth value.
            LabelCell=SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight()[Label]
                +SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[Value];
            ValueCell=SNullWidget::NullWidget;
        }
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
    else if (Page==EFieldPage::Print && PrintImage)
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
        + SOverlay::Slot()[ SNew(SShading, Options.HighContrast ? FLinearColor::Black : HUD->SlateSea, PreviewHDR ? FMath::Min(Scale,.85f) : Scale, Page==EFieldPage::Print && PrintImage.IsValid())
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
