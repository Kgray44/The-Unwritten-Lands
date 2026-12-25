#include "CompassManual.h"
#include "CompassManualPages.h"
#include "CompassEditableInk.h"
#include "WayfinderManuscriptFont.h"
#include "WayfinderMenu.h"
#include "../Compass/Units.h"
#include "../Compass/FolioMotion.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Templates/UnrealTemplate.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Layout/Children.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Text/STextBlock.h"
#include "String/LexFromString.h"

namespace {
FString Str(const std::string& S){return FString(UTF8_TO_TCHAR(S.c_str()));}
std::string Utf8(const FString& S){return std::string(TCHAR_TO_UTF8(*S));}
FLinearColor Tone(uint8 R,uint8 G,uint8 B){return FLinearColor::FromSRGBColor(FColor(R,G,B));}
const FSlateBrush* White(){return FCoreStyle::Get().GetBrush("WhiteBrush");}
using EFace=Wayfinder::ManuscriptFont::EFace;
FSlateFontInfo Type(int32 Size,bool Bold,float Scale=1.f,int32 Tracking=0,bool Contrast=false,EFace Role=EFace::Utility)
{
    return Wayfinder::ManuscriptFont::Make(Role,Compass::Folio::ScaledPoints(Size,Scale),
        Bold?TEXT("Bold"):TEXT("Regular"),Tracking,Contrast);
}
FString DepthName(Compass::Depth D)
{
    switch(D){case Compass::Depth::Simple:return TEXT("Simple");case Compass::Depth::Advanced:return TEXT("Advanced");default:return TEXT("Expert");}
}
FString ScopeName(Compass::Scope S)
{
    using Compass::Scope;
    switch(S){case Scope::Installation:return TEXT("Installation");case Scope::Device:return TEXT("This device");case Scope::Display:return TEXT("This display");
    case Scope::LocalPlayer:return TEXT("This player");case Scope::Profile:return TEXT("Player profile");case Scope::InputDevice:return TEXT("Input device");case Scope::Character:return TEXT("Character");
    case Scope::World:return TEXT("World");case Scope::SharedWorld:return TEXT("Shared world");case Scope::Server:return TEXT("Host / server");case Scope::Session:return TEXT("Session");
    case Scope::Experiment:return TEXT("Isolated experiment");case Scope::Preview:return TEXT("Temporary preview");default:return TEXT("Developer diagnostics");}
}
FString TimingName(Compass::Timing T)
{
    using Compass::Timing;
    switch(T){case Timing::Immediate:return TEXT("On Apply");case Timing::ConfirmedPreview:return TEXT("Confirm safe preview");case Timing::SafeTick:return TEXT("At a safe simulation boundary");
    case Timing::Reload:return TEXT("Reload required");case Timing::Restart:return TEXT("Restart required");case Timing::CreationOnly:return TEXT("New worlds only");default:return TEXT("Migration required");}
}
double DisplayNumber(double N,const Compass::Definition& D)
{
    if(D.StorageUnit.empty()||D.Unit.empty()||D.Unit==D.StorageUnit)return N;
    return Compass::Units::Convert(N,D.StorageUnit,D.Unit).value_or(N);
}
std::string DisplayUnit(const Compass::Definition& D)
{
    if(D.StorageUnit.empty()||D.Unit==D.StorageUnit)return D.Unit;
    return Compass::Units::Convert(1.,D.StorageUnit,D.Unit)?D.Unit:D.StorageUnit;
}
FString FormatValue(const Compass::Value& V,const Compass::Definition& D)
{
    FString Out;
    if(const auto* B=std::get_if<bool>(&V))return *B?TEXT("On"):TEXT("Off");
    if(const auto* I=std::get_if<std::int64_t>(&V))Out=FString::Printf(TEXT("%.*f"),D.Limits?int32(D.Limits->Precision):0,DisplayNumber(double(*I),D));
    else if(const auto* N=std::get_if<double>(&V))Out=FString::Printf(TEXT("%.*f"),D.Limits?int32(D.Limits->Precision):2,DisplayNumber(*N,D));
    else if(const auto* S=std::get_if<std::string>(&V))return Str(*S);
    else if(const auto* BindingValue=std::get_if<Compass::Binding>(&V))return Str(BindingValue->Primary.empty()?std::string("Unbound"):BindingValue->Primary)+(BindingValue->Secondary.empty()?FString():TEXT(" / ")+Str(BindingValue->Secondary));
    else if(const auto* BoundsValue=std::get_if<Compass::Bounds>(&V))Out=FString::Printf(TEXT("%.*f – %.*f"),D.Limits?int32(D.Limits->Precision):2,DisplayNumber(BoundsValue->Lower,D),D.Limits?int32(D.Limits->Precision):2,DisplayNumber(BoundsValue->Upper,D));
    else if(const auto* C=std::get_if<Compass::Color>(&V))return FString::Printf(TEXT("R %.2f  G %.2f  B %.2f"),C->Channels[0],C->Channels[1],C->Channels[2]);
    else if(const auto* L=std::get_if<Compass::TextList>(&V)){TArray<FString> Parts;for(const auto& E:*L)Parts.Add(Str(E));return FString::Join(Parts,TEXT(", "));}
    const auto Unit=DisplayUnit(D);return Out+(Unit.empty()?FString():TEXT(" ")+Str(Unit));
}
double Numeric(const Compass::Value& V)
{
    if(auto I=std::get_if<std::int64_t>(&V))return double(*I);
    if(auto N=std::get_if<double>(&V))return *N;
    return 0.;
}
Compass::Value Quantized(const Compass::Definition& D,double X)
{
    const auto& L=*D.Limits;
    const double N=FMath::Clamp(L.Minimum+std::round((X-L.Minimum)/L.Step)*L.Step,L.Minimum,L.Maximum);
    return D.Type==Compass::Kind::Integer?Compass::Value(static_cast<std::int64_t>(std::round(N))):Compass::Value(N);
}

// Paper opening is paint-only. The interactive folio is available at
// full size on the first frame; moving roll edges never move hit targets.
// UE5.9 Slate RequiredArgs supports at most five arguments. Pack the
// complete appearance by value as one required argument.
struct FCompassPaperAppearance {FLinearColor Page,Shade,Ink,Brass;bool High,Animate;};
class SCompassPaper final:public SLeafWidget
{
    FLinearColor Page,Shade,Ink,Brass;bool High=false,Opening=false;
    double Started=0.,Elapsed=.28;
public:
    SLATE_BEGIN_ARGS(SCompassPaper){} SLATE_END_ARGS()
    void Construct(const FArguments&,FCompassPaperAppearance A){
        Page=A.Page;Shade=A.Shade;Ink=A.Ink;Brass=A.Brass;High=A.High;Opening=A.Animate&&!A.High;Elapsed=Opening?0.:.28;
        if(Opening){Started=FPlatformTime::Seconds();RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SCompassPaper::RollTick));}
    }
    EActiveTimerReturnType RollTick(double,float){
        Elapsed=FPlatformTime::Seconds()-Started;Invalidate(EInvalidateWidgetReason::Paint);
        if(Elapsed>=.28){Opening=false;return EActiveTimerReturnType::Stop;}return EActiveTimerReturnType::Continue;
    }
    FVector2D ComputeDesiredSize(float)const override{return FVector2D::ZeroVector;}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle& Style,bool)const override
    {
        const FVector2f V(G.GetLocalSize());const auto PG=G.ToPaintGeometry();const auto Tint=Style.GetColorAndOpacityTint();
        FSlateDrawElement::MakeBox(E,Layer,PG,White(),ESlateDrawEffect::None,Page*Tint);
        if(High||V.X<30.f||V.Y<30.f)return Layer;
        auto Stroke=[&](TArray<FVector2f> P,FLinearColor Color,float W=1.f,int32 Offset=2){FSlateDrawElement::MakeLines(E,Layer+Offset,PG,MoveTemp(P),ESlateDrawEffect::None,Color*Tint,true,W);};
        const auto EdgeShade=(Shade*.82f).CopyWithNewOpacity(1.f);
        TArray<FSlateGradientStop> Stops;
        Stops.Emplace(FVector2f(0,0),EdgeShade*Tint);
        Stops.Emplace(FVector2f(V.X*.014f,0),Shade*Tint);
        Stops.Emplace(FVector2f(V.X*.06f,0),Page*Tint);
        Stops.Emplace(FVector2f(V.X*.48f,0),Page*Tint);
        Stops.Emplace(FVector2f(V.X*.93f,0),Page*Tint);
        Stops.Emplace(FVector2f(V.X*.985f,0),Shade*Tint);
        Stops.Emplace(FVector2f(V.X,0),EdgeShade*Tint);
        FSlateDrawElement::MakeGradient(E,Layer+1,PG,MoveTemp(Stops),Orient_Vertical);
        // Fibres are deliberately quiet and deterministic; keep writing area readable.
        auto Fibre=Ink.CopyWithNewOpacity(.026f);
        for(int32 I=0;I<60;++I){const uint32 H=uint32(I+1)*2654435761u;const float X=8.f+float(H&65535u)/65535.f*(V.X-16.f);const float Y=8.f+float(H>>16)/65535.f*(V.Y-16.f);
            Stroke({{X,Y},{FMath::Min(X+6.f+float(I%8),V.X-4.f),Y+float(I%3-1)}},Fibre,.65f);}
        // The physical leaf is ruled and bound, not a tiled card backdrop.
        const auto Edge=Ink.CopyWithNewOpacity(.24f);const auto Gold=Brass.CopyWithNewOpacity(.47f);
        Stroke({{9,17},{9,9},{V.X-9,9},{V.X-9,17}},Edge,.9f);
        Stroke({{9,V.Y-17},{9,V.Y-9},{V.X-9,V.Y-9},{V.X-9,V.Y-17}},Edge,.9f);
        Stroke({{16,14},{V.X-16,14}},Gold,.8f);Stroke({{16,V.Y-14},{V.X-16,V.Y-14}},Gold,.8f);
        // Stitch and stacked edge details stay entirely in the outer 9px
        // margin. They never create hit targets or affect layout under motion.
        Stroke({{3,11},{3,V.Y-11}},Ink.CopyWithNewOpacity(.36f),1.35f);
        Stroke({{6,11},{6,V.Y-11}},Brass.CopyWithNewOpacity(.34f),.85f);
        Stroke({{V.X-4,11},{V.X-4,V.Y-11}},Ink.CopyWithNewOpacity(.21f),.85f);
        for(float Y0=35.f;Y0<V.Y-30.f;Y0+=23.f)
            Stroke({{3,Y0-3},{7,Y0},{3,Y0+3}},Ink.CopyWithNewOpacity(.35f),1.f);
        for(int32 I=0;I<4;++I){
            const float X=I%2?V.X-12.f:12.f,Y0=I/2?V.Y-12.f:12.f;
            const float DX=I%2?-1.f:1.f,DY=I/2?-1.f:1.f;
            Stroke({{X+DX*13,Y0},{X,Y0},{X,Y0+DY*13}},Gold,.95f);
            Stroke({{X+DX*5,Y0},{X+DX*9,Y0+DY*5},{X+DX*5,Y0+DY*9},{X,Y0+DY*5}},Edge,.75f);
        }
        // A tiny abstract pen-line flows across the bottom margin; not a
        // fictitious map or world representation.
        const float X0=V.X*.42f,X1=V.X*.58f,Y=V.Y-8.f;
        Stroke({{X0,Y},{V.X*.465f,Y-2},{V.X*.5f,Y},{V.X*.53f,Y-2},{X1,Y}},Ink.CopyWithNewOpacity(.35f),.8f);
        if(Opening){
            const auto R=Compass::Folio::Opening(V.X,Elapsed,false);
            for(double X:{R.Left,R.Right}){
                const float Local=float(X);if(Local<4.f||Local>V.X-4.f)continue;
                // Moving highlight and shadow simulate a rolled vellum edge
                // behind content; no clipping of controls, no blocking input.
                Stroke({{Local,15},{Local,V.Y-15}},Shade.CopyWithNewOpacity(float(R.Opacity)),9.f,3);
                Stroke({{Local-3.f,16},{Local-3.f,V.Y-16}},Page.CopyWithNewOpacity(float(R.Opacity)),2.f,4);
                Stroke({{Local+4.f,17},{Local+4.f,V.Y-17}},Ink.CopyWithNewOpacity(float(R.Opacity)*.43f),1.f,4);
            }
        }
        return Layer+4;
    }
};
// Vertical binding folds between leaves, not another interactive panel.
class SCompassLeafGutter final:public SLeafWidget
{
    FLinearColor Shade,Ink,Paper;bool High=false;
public:
    SLATE_BEGIN_ARGS(SCompassLeafGutter){} SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor S,FLinearColor I,FLinearColor P,bool H){Shade=S;Ink=I;Paper=P;High=H;}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(1.,0.);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 L,const FWidgetStyle& Style,bool)const override{
        const FVector2f V(G.GetLocalSize());const auto PG=G.ToPaintGeometry();const auto Tint=Style.GetColorAndOpacityTint();
        if(V.X<2.f||V.Y<12.f)return L;
        auto Line=[&](TArray<FVector2f> Path,FLinearColor C,float W){FSlateDrawElement::MakeLines(E,L,PG,MoveTemp(Path),ESlateDrawEffect::None,C*Tint,true,W);};
        const float X=V.X*.5f;
        if(High){Line({{X,0},{X,V.Y}},Ink,1.f);return L;}
        Line({{X-2,3},{X-2,V.Y-3}},Shade.CopyWithNewOpacity(.65f),2.8f);
        Line({{X,1},{X,V.Y-1}},Ink.CopyWithNewOpacity(.32f),1.1f);
        Line({{X+2,3},{X+2,V.Y-3}},Paper,1.1f);
        return L;
    }
};
// Consistent original engraved icon library, drawn at actual viewport resolution.
class SCompassSign final:public SLeafWidget
{
    FString Group;FLinearColor Ink;TFunction<FLinearColor()> ReadInk;bool Animated=false;double Start=0.;float Progress=1.f;
public:
    SLATE_BEGIN_ARGS(SCompassSign){} SLATE_END_ARGS()
    void Construct(const FArguments&,FString InGroup,FLinearColor InInk,bool Animate=false,TFunction<FLinearColor()> InReadInk={})
    {Group=MoveTemp(InGroup);Ink=InInk;ReadInk=MoveTemp(InReadInk);Animated=Animate;Progress=Animate?0.f:1.f;if(Animate)RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SCompassSign::DrawTick));}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(34,34);}
    EActiveTimerReturnType DrawTick(double Now,float){if(!Start)Start=Now;Progress=FMath::Clamp(float((Now-Start)/.18),0.f,1.f);Invalidate(EInvalidateWidgetReason::Paint);return Progress<1?EActiveTimerReturnType::Continue:EActiveTimerReturnType::Stop;}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool)const override
    {
        const FVector2f Size(G.GetLocalSize());const float S=FMath::Min(Size.X,Size.Y)/32.f;const auto O=Size*.5f-FVector2f(16,16)*S;const auto T=(ReadInk?ReadInk():Ink)*Style.GetColorAndOpacityTint();
        Compass::Folio::Drawing Lines;
        auto Line=[&](const TArray<FVector2f>& P){Compass::Folio::Stroke Path;for(const auto& V:P)Path.push_back({V.X,V.Y});Lines.push_back(std::move(Path));};
        auto Ring=[&](float X,float Y,float R){TArray<FVector2f>P;P.Reserve(25);for(int I=0;I<=24;++I){float A=2*PI*I/24.f;P.Add({X+R*FMath::Cos(A),Y+R*FMath::Sin(A)});}Line(MoveTemp(P));};
        if(Group.Contains(TEXT("Display"))||Group.Contains(TEXT("Graphics"))){Line({{4,6},{28,6},{28,23},{4,23},{4,6}});Line({{16,23},{16,28},{10,28},{22,28}});Ring(19,12,3);Line({{7,20},{13,13},{20,20},{25,16}});}
        else if(Group.Contains(TEXT("Audio"))){Line({{4,12},{10,12},{17,6},{17,26},{10,20},{4,20},{4,12}});Line({{22,11},{25,16},{22,21}});Line({{26,6},{29,10},{30,16},{29,22},{26,26}});}
        else if(Group.Contains(TEXT("Camera"))){Line({{4,10},{11,10},{13,6},{20,6},{23,10},{28,10},{28,25},{4,25},{4,10}});Ring(16,17,6);Ring(16,17,3);}
        else if(Group.Contains(TEXT("Control"))||Group.Contains(TEXT("Input"))){Line({{4,12},{8,7},{24,7},{28,12},{30,23},{26,26},{20,19},{12,19},{6,26},{2,23},{4,12}});Line({{7,12},{7,18}});Line({{4,15},{10,15}});Ring(24,13,1);Ring(21,16,1);}
        else if(Group.Contains(TEXT("Flight"))||Group.Contains(TEXT("Kestrel"))){Line({{2,18},{9,10},{16,4},{23,10},{30,18},{20,15},{16,23},{12,15},{2,18}});Line({{16,4},{16,23},{16,29}});Line({{9,10},{12,15},{16,18},{20,15},{23,10}});}
        else if(Group.Contains(TEXT("Accessibility"))){Ring(16,16,12);Ring(16,9,2.5f);Line({{7,14},{25,14}});Line({{16,12},{16,23},{11,28}});Line({{16,23},{21,28}});}
        else if(Group.Contains(TEXT("World"))||Group.Contains(TEXT("Creation"))||Group.Contains(TEXT("Land"))){Line({{1,24},{10,8},{17,19},{23,12},{31,24},{1,24}});Line({{6,15},{10,18},{14,15}});Line({{8,30},{14,26},{20,27},{24,25}});}
        else if(Group.Contains(TEXT("Physics"))||Group.Contains(TEXT("Lab"))){Line({{11,4},{21,4},{21,12},{28,25},{25,28},{7,28},{4,25},{11,12},{11,4}});Line({{8,20},{13,17},{20,21},{24,19}});Ring(17,23,2);}
        else if(Group.Contains(TEXT("Performance"))||Group.Contains(TEXT("Advisor"))){Line({{4,4},{4,28},{30,28}});Line({{7,23},{11,17},{15,20},{21,8},{28,12}});Ring(21,8,2);}
        else if(Group.Contains(TEXT("Preset"))||Group.Contains(TEXT("Pin"))||Group.Contains(TEXT("Bookmark"))){Line({{8,4},{24,4},{24,28},{16,22},{8,28},{8,4}});Line({{12,10},{20,10}});Line({{12,14},{20,14}});}
        else if(Group.Contains(TEXT("Profile"))||Group.Contains(TEXT("Journal"))){Line({{6,3},{25,3},{25,29},{6,29},{6,3}});Line({{10,3},{10,29}});Ring(17,11,3);Line({{13,17},{17,15},{21,17},{21,21},{13,21},{13,17}});Line({{13,24},{21,24}});}
        else if(Group.Contains(TEXT("Units"))){Line({{5,23},{23,5},{28,10},{10,28},{5,23}});Line({{9,19},{12,22}});Line({{13,15},{16,18}});Line({{17,11},{20,14}});}
        else {Ring(16,16,12);Ring(16,16,6);Line({{16,1},{19,13},{31,16},{19,19},{16,31},{13,19},{1,16},{13,13},{16,1}});}
        for(const auto& Path:Compass::Folio::Trace(Lines,Progress)){
            TArray<FVector2f> P;P.Reserve(int32(Path.size()));
            for(const auto& V:Path)P.Add(O+FVector2f(float(V.X),float(V.Y))*S);
            FSlateDrawElement::MakeLines(Out,Layer,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,T,true,FMath::Max(.8f,1.45f*S));
        }
        return Layer;
    }
};
class SCompassStroke final:public SLeafWidget
{
    FLinearColor Ink;double Start=0.;float Progress=1.f;
public:
    SLATE_BEGIN_ARGS(SCompassStroke){} SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor Tint,bool Animate){Ink=Tint;Progress=Animate?0:1;if(Animate)RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SCompassStroke::DrawTick));}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(0,5);}
    EActiveTimerReturnType DrawTick(double Now,float){if(!Start)Start=Now;Progress=FMath::Clamp(float((Now-Start)/.21),0.f,1.f);Invalidate(EInvalidateWidgetReason::Paint);return Progress<1?EActiveTimerReturnType::Continue:EActiveTimerReturnType::Stop;}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 L,const FWidgetStyle&,bool)const override
    {
        const auto V=FVector2f(G.GetLocalSize());
        const Compass::Folio::Drawing Full{{{0,V.Y*.7f},{V.X*.39f,V.Y*.36f},{V.X*.81f,V.Y*.58f},{V.X,V.Y*.42f}}};
        for(const auto& Path:Compass::Folio::Trace(Full,Progress)){TArray<FVector2f> Points;for(const auto& P:Path)Points.Add(FVector2f(float(P.X),float(P.Y)));
            FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,Ink,true,1.3f);}
        return L;
    }
};
// Real Slate buttons own activation; this passive backing merely follows
// hover/press in time and settles, even if the cursor stops moving.
struct FCompassActionAppearance {FLinearColor Pine,Ink,Paper,Brass;bool Primary,High,Reduced;};
class SCompassActionInk final:public SLeafWidget
{
    FLinearColor Pine,Ink,Paper,Brass;bool Primary=false,High=false,Reduced=false,Hovered=false,Pressed=false,Animating=false;
    Compass::Folio::Envelope Motion;TWeakPtr<SButton> Owner;
public:
    SLATE_BEGIN_ARGS(SCompassActionInk){} SLATE_END_ARGS()
    void Construct(const FArguments&,FCompassActionAppearance A){Pine=A.Pine;Ink=A.Ink;Paper=A.Paper;Brass=A.Brass;Primary=A.Primary;High=A.High;Reduced=A.Reduced;}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D::ZeroVector;}
    void Observe(const TSharedRef<SButton>& Button){Owner=Button;}
    void Hover(bool In){Hovered=In;Retarget();}
    void Press(bool In){Pressed=In;Retarget();}
    void Retarget(){
        Motion.Retarget(Pressed?1.:Hovered?.68:0.,FPlatformTime::Seconds(),Pressed?.065:.11,Reduced);
        Invalidate(EInvalidateWidgetReason::Paint);
        if(!Animating&&!Motion.Settled(FPlatformTime::Seconds())){Animating=true;RegisterActiveTimer(0,FWidgetActiveTimerDelegate::CreateSP(this,&SCompassActionInk::Update));}
    }
    EActiveTimerReturnType Update(double,float){Invalidate(EInvalidateWidgetReason::Paint);if(Motion.Settled(FPlatformTime::Seconds())){Animating=false;return EActiveTimerReturnType::Stop;}return EActiveTimerReturnType::Continue;}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle& Style,bool)const override{
        const FVector2f V(G.GetLocalSize());if(V.X<3.f||V.Y<3.f)return L;
        const auto PG=G.ToPaintGeometry();const auto Tint=Style.GetColorAndOpacityTint();const float A=float(Motion.Value(FPlatformTime::Seconds()));
        const auto Button=Owner.Pin();const bool Focused=Button&&Button->HasKeyboardFocus();
        auto Line=[&](TArray<FVector2f> Path,FLinearColor Color,float Width){FSlateDrawElement::MakeLines(Out,L+1,PG,MoveTemp(Path),ESlateDrawEffect::None,Color*Tint,true,Width);};
        // Primary actions have a broad pine ink field. Neutral actions are
        // paper with a short feather/nib, not boxes fighting the content.
        const auto Fill=Primary?(High?Brass:FMath::Lerp(Pine,Pine*.78f,A)):Paper.CopyWithNewOpacity(High?.8f:.14f+.40f*A);
        FSlateDrawElement::MakeBox(Out,L,PG,White(),ESlateDrawEffect::None,Fill*Tint);
        if(High){Line({{1,1},{V.X-1,1},{V.X-1,V.Y-1},{1,V.Y-1},{1,1}},(Primary?FLinearColor::Black:Ink).CopyWithNewOpacity(.9f),Hovered||Pressed||Focused?2.f:1.f);return L+1;}
        const float Y=V.Y-3.f;
        const auto Brush=Primary?Brass:Ink;
        if(Focused){const float X=3.f,Y0=3.f;Line({{X,Y0+8},{X,Y0},{X+8,Y0}},Primary?Brass:Pine,1.7f);Line({{V.X-X-8,V.Y-Y0},{V.X-X,V.Y-Y0},{V.X-X,V.Y-Y0-8}},Primary?Brass:Pine,1.7f);}
        Line({{3,Y},{V.X*.42f,Y-1.f},{V.X-4.f,Y}},Brush.CopyWithNewOpacity(Primary?.68f:.19f+.45f*A),1.2f);
        if(A>.02f){const float Nib=3.f+FMath::Max(0.f,V.X-9.f)*A;
            Line({{Nib,Y},{Nib-3.f,Y-3.f},{Nib-5.f,Y}},Brush.CopyWithNewOpacity(.6f*A),1.1f);}
        return L+1;
    }
};
const FSliderStyle& InstrumentSliderStyle(){
    static const FSliderStyle Style=[]{
        FSliderStyle Result=FCoreStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
        const FSlateRoundedBoxBrush Thumb(FLinearColor::White,FVector2f(14.f,14.f));
        const FSlateRoundedBoxBrush Hover(FLinearColor::White,FVector2f(14.f,19.f));
        Result.SetNormalThumbImage(Thumb).SetHoveredThumbImage(Hover);return Result;
    }();return Style;
}
class SCompassSliderInk final:public SLeafWidget
{
    TFunction<float()> Read;FLinearColor Pine,Muted;bool High=false;
public:
    SLATE_BEGIN_ARGS(SCompassSliderInk){} SLATE_END_ARGS()
    void Construct(const FArguments&,TFunction<float()> In,FLinearColor P,FLinearColor M,bool H){Read=MoveTemp(In);Pine=P;Muted=M;High=H;}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(0.,14.);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle& Style,bool)const override{
        const FVector2f V(G.GetLocalSize());const float X0=7.f,X1=FMath::Max(X0,V.X-7.f),Y=V.Y*.5f;
        const float Current=X0+(X1-X0)*FMath::Clamp(Read?Read():0.f,0.f,1.f);const auto Tint=Style.GetColorAndOpacityTint();
        auto Line=[&](TArray<FVector2f> P,FLinearColor Color,float W){FSlateDrawElement::MakeLines(Out,L,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,Color*Tint,true,W);};
        Line({{X0,Y},{X1,Y}},Muted.CopyWithNewOpacity(High?.9f:.35f),1.3f);
        for(int32 I=0;I<=10;++I){const float X=FMath::Lerp(X0,X1,I*.1f);Line({{X,Y+3},{X,Y+(I%5?5.f:7.f)}},Muted.CopyWithNewOpacity(High?.95f:.42f),.8f);}
        if(Current>X0)Line({{X0,Y},{Current,Y}},Pine,2.4f);return L;
    }
};
// Measurement plate is an exact registry range illustration, not a
// simulated frame-rate or invented before/after scene.
struct FCompassMeasure {
    TOptional<float> Effective,Requested,Pending,Factory;
};
class SCompassMeasurePlate final:public SLeafWidget
{
    FCompassMeasure Reading;FLinearColor Ink,Muted,Pine,Warning;
public:
    SLATE_BEGIN_ARGS(SCompassMeasurePlate){} SLATE_END_ARGS()
    void Construct(const FArguments&,FCompassMeasure R,FLinearColor I,FLinearColor M,FLinearColor P,FLinearColor W){Reading=MoveTemp(R);Ink=I;Muted=M;Pine=P;Warning=W;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(160.,68.);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle& Style,bool)const override{
        const FVector2f V(G.GetLocalSize());if(V.X<28.f||V.Y<45.f)return L;
        const auto Tint=Style.GetColorAndOpacityTint();const float A=12.f,B=V.X-12.f;const auto PG=G.ToPaintGeometry();
        auto Line=[&](TArray<FVector2f> P,FLinearColor Color,float W=1.f){FSlateDrawElement::MakeLines(Out,L,PG,MoveTemp(P),ESlateDrawEffect::None,Color*Tint,true,W);};
        for(int32 I=0;I<=10;++I){const float X=FMath::Lerp(A,B,I*.1f);Line({{X,7},{X,12.f+(I%5?0.f:3.f)}},Muted.CopyWithNewOpacity(.55f),.8f);}
        Line({{A,7},{B,7}},Ink,1.1f);
        for(float Y:{22.f,35.f,48.f,60.f})Line({{A,Y},{B,Y}},Muted.CopyWithNewOpacity(.18f),.7f);
        const auto At=[&](float F){return FMath::Lerp(A,B,FMath::Clamp(F,0.f,1.f));};
        if(Reading.Effective){const float X=At(*Reading.Effective);TArray<FVector2f> Ring;
            for(int32 I=0;I<=16;++I){const float Angle=2.f*PI*I/16.f;Ring.Add({X+4.f*FMath::Cos(Angle),22.f+4.f*FMath::Sin(Angle)});}Line(MoveTemp(Ring),Pine,1.6f);}
        if(Reading.Requested){const float X=At(*Reading.Requested);Line({{X-3,32},{X+3,32},{X+3,38},{X-3,38},{X-3,32}},Ink,1.3f);}
        if(Reading.Pending){const float X=At(*Reading.Pending);Line({{X,43},{X+4,51},{X-4,51},{X,43}},Warning,1.5f);}
        if(Reading.Factory){const float X=At(*Reading.Factory);Line({{X,55},{X,65}},Muted,1.5f);}
        return L;
    }
};
}

void SCompassManual::Construct(const FArguments&,TSharedRef<FCompassManualServices> InServices,const FWayfinderSession& S,FString InitialCategory)
{
    Services=InServices;Depth=Services->InitialDepth;
    const auto& P=S.Preferences->Options;
    TextScale=FMath::Clamp(P.Scale*.01f,1.f,1.6f);HighContrast=P.HighContrast;ReduceMotion=P.ReducedMotion;Solo=S.Solo();FrontDoor=S.FrontDoor;CanFieldPerformance=S.OffersPerformance();CanSurvey=Solo&&S.IsReady()&&!!S.WorldProvider&&S.Island()&&!S.Island()->IsShowcase()&&!S.Island()->LanternComparison;
    {FGuid Source;int32 Version=0;CanCreateIsland=S.PC.IsValid()&&S.PC->CompassIslandSource(Source,Version);}
    WorldRuleStatus=TEXT("Authority: ")+S.SessionLabel()+TEXT(". Shared rule revision writes are not admitted by the existing native owners.");
    if(const auto* Land=S.Island())WorldRuleStatus+=FString::Printf(TEXT("\nCurrent recipe (read-only): genesis v%d | seed %d | radius %.0f m | relief %.0f m | forest edition %d | bank edition %d."),
        Land->Recipe.Version,Land->Recipe.Seed,Land->Recipe.Radius,Land->Recipe.Relief,Land->Recipe.ForestVersion,Land->Recipe.BankEdition);
    SetPalette();
    const TArray<FString> Preferred={TEXT("Display"),TEXT("Graphics"),TEXT("Audio"),TEXT("Controls"),TEXT("Camera"),TEXT("Accessibility"),TEXT("Interface"),TEXT("Flight"),TEXT("Units"),TEXT("Navigation"),TEXT("Sailing"),TEXT("World Creation"),TEXT("World Rules"),TEXT("Physics"),TEXT("Presets"),TEXT("Performance"),TEXT("Laboratory")};
    TSet<FString> Found;
    if(Services->Registry)for(const auto& Pair:Services->Registry->All())Found.Add(Str(Pair.second.Category));
    for(const auto& C:Preferred)if(Found.Remove(C))Categories.Add(C);
    TArray<FString> Other=Found.Array();Other.Sort();Categories.Append(Other);
    Categories.AddUnique(TEXT("World Creation"));Categories.AddUnique(TEXT("World Rules"));Categories.AddUnique(TEXT("Profiles"));Categories.AddUnique(TEXT("Change journal"));Categories.AddUnique(TEXT("Presets"));Categories.AddUnique(TEXT("Performance advisor"));Categories.AddUnique(TEXT("Laboratory"));if(Services->Inspect)Categories.AddUnique(TEXT("Developer"));
    if(Categories.Num())Category=Categories.Contains(InitialCategory)?InitialCategory:Categories[0];
    ActiveCategory=FMath::Max(0,Categories.IndexOfByKey(Category));
    Build();
}
SCompassManual::~SCompassManual(){EndCompare();CancelBindingCapture(false);}

void SCompassManual::SetPalette(){
    Paper=HighContrast?FLinearColor::Black:Tone(244,227,188);PaperShade=HighContrast?Paper:Tone(225,199,153);
    Ink=HighContrast?FLinearColor::White:Tone(42,37,28);Muted=HighContrast?Ink:Tone(92,73,49);
    Pine=HighContrast?Tone(255,219,119):Tone(24,63,53);Brass=HighContrast?Pine:Tone(173,117,51);Warning=HighContrast?Tone(255,190,112):Tone(161,61,46);
}

bool SCompassManual::RefreshPresentation(){
    if(RebuildingPresentation||!Services||!Services->Read||SliderDragId.IsSet())return false;
    auto EffectiveBool=[this](const char* Id,bool Fallback){
        const auto R=Services->Read(Id);if(R.Effective.IsSet())if(const auto* V=std::get_if<bool>(&R.Effective.GetValue()))return *V;return Fallback;};
    const bool Contrast=EffectiveBool("Accessibility.HighContrast",HighContrast);
    const bool Motion=EffectiveBool("Accessibility.ReducedMotion",ReduceMotion);
    float Scale=TextScale;const auto R=Services->Read("Accessibility.InterfaceScale");
    if(R.Effective.IsSet())if(const auto* V=std::get_if<std::string>(&R.Effective.GetValue())){
        FString Percent=Str(*V);int32 Amount=0;
        if(Percent.RemoveFromEnd(TEXT("%"))&&LexTryParseString(Amount,*Percent)&&Amount>=100&&Amount<=160)Scale=Amount*.01f;
    }
    if(Contrast==HighContrast&&Motion==ReduceMotion&&FMath::IsNearlyEqual(Scale,TextScale))return false;
    EndCompare();const float Offset=BodyScroll?BodyScroll->GetScrollOffset():0.f;
    HighContrast=Contrast;ReduceMotion=Motion;TextScale=Scale;SetPalette();
    if(LastSize.X>0&&LastSize.Y>0)Compact=LastSize.X<1100*TextScale||LastSize.Y<560*TextScale;
    // Rebuild with same category, search, selected field and draft. No
    // motion after the actual owner changes Reduced Motion.
    TGuardValue<bool> Guard(RebuildingPresentation,true);Build();if(BodyScroll)BodyScroll->SetScrollOffset(Offset);FocusManual();return true;
}

const Compass::Definition* SCompassManual::Definition(const Compass::Id& Id) const
{return Services&&Services->Registry?Services->Registry->Find(Id):nullptr;}
const FCompassFieldValue& SCompassManual::Value(const Compass::Id& Id)const
{static const FCompassFieldValue Missing;const auto I=Cache.find(Id);return I==Cache.end()?Missing:I->second;}
TOptional<Compass::Value> SCompassManual::Shown(const Compass::Id& Id)const
{
    if(SliderDragId.IsSet()&&SliderDragId.GetValue()==Id&&SliderDragValue.IsSet())return SliderDragValue;
    const auto& R=Value(Id);if(R.Pending.IsSet())return R.Pending;if(R.Requested.IsSet())return R.Requested;return R.Effective;
}
FText SCompassManual::ValueText(const Compass::Id& Id)const
{const auto* D=Definition(Id);const auto V=Shown(Id);return FText::FromString(D&&V.IsSet()?FormatValue(V.GetValue(),*D):FString(TEXT("Not available")));}
FText SCompassManual::FieldState(const Compass::Id& Id)const
{
    const auto& R=Value(Id);
    if(!R.Available)return FText::FromString(TEXT("Unavailable · see field note"));
    FString S=R.Pending.IsSet()?TEXT("Pending"):R.Modified?TEXT("Modified"):TEXT("Current");
    if(R.Protected)S+=TEXT(" · Protected");if(R.Pinned)S+=TEXT(" · Pinned");
    return FText::FromString(S);
}
int32 SCompassManual::Pending()const{return Services&&Services->PendingCount?Services->PendingCount():0;}
bool SCompassManual::IsInstrumentView()const{
    return Filter==EFilter::Category&&Search.IsEmpty()&&(Category==TEXT("Profiles")||Category==TEXT("Presets")||
        Category==TEXT("Change journal")||Category==TEXT("Laboratory")||Category==TEXT("Performance advisor")||
        Category==TEXT("World Creation")||Category==TEXT("Developer"));
}
bool SCompassManual::HasFocusedTextEditor()const{
    if(!FSlateApplication::IsInitialized())return false;
    const auto Focus=FSlateApplication::Get().GetKeyboardFocusedWidget();
    if(!Focus)return false;const auto Type=Focus->GetType();
    return Type==FName(TEXT("SEditableText"))||Type==FName(TEXT("SEditableTextBox"))||
           Type==FName(TEXT("SMultiLineEditableText"))||Type==FName(TEXT("SMultiLineEditableTextBox"))||
           Type==FName(TEXT("SInlineEditableTextBlock"));
}
void SCompassManual::FocusManual(){
    if(!FSlateApplication::IsInitialized())return;
    if(BindingCaptureId.IsSet()){FSlateApplication::Get().SetKeyboardFocus(SharedThis(this),EFocusCause::SetDirectly);return;}
    if(IsInstrumentView()&&Rows){
        const auto Find=[](auto&& Self,const TSharedRef<SWidget>& W)->TSharedPtr<SWidget>{
            if(!W->GetVisibility().IsVisible()||!W->IsEnabled())return {};
            if(W->SupportsKeyboardFocus())return W;
            if(auto* Children=W->GetChildren())for(int32 I=0;I<Children->Num();++I)if(const auto Child=Self(Self,Children->GetChildAt(I)))return Child;
            return {};
        };
        if(const auto W=Find(Find,Rows.ToSharedRef())){FSlateApplication::Get().SetKeyboardFocus(W.ToSharedRef(),EFocusCause::SetDirectly);return;}
    }
    FSlateApplication::Get().SetKeyboardFocus(SharedThis(this),EFocusCause::SetDirectly);
}
TSharedRef<SWidget> SCompassManual::Label(FString T,int32 Size,FLinearColor Color,bool Bold)const
{return SNew(STextBlock).Text(FText::FromString(MoveTemp(T))).Font(Type(Size,Bold,TextScale,0,HighContrast,Compass::Folio::ReadingRole(Size,true))).ColorAndOpacity(Color==FLinearColor::Transparent?Ink:Color).AutoWrapText(true).LineHeightPercentage(1.15f);}
TSharedRef<SWidget> SCompassManual::Rule()const
{return SNew(SBox).HeightOverride(1.0f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Muted.CopyWithNewOpacity(HighContrast?.85f:.27f)).Padding(0)];}
TSharedRef<SWidget> SCompassManual::Action(FString T,TFunction<void()> Callback,bool Primary,bool Enabled)
{
    const auto Brush=SNew(SCompassActionInk,(FCompassActionAppearance{Pine,Ink,PaperShade,Brass,Primary,HighContrast,ReduceMotion}));
    const auto AccessibleLabel=T;Brush->SetVisibility(EVisibility::HitTestInvisible);
    TSharedPtr<SButton> Button;
    SAssignNew(Button,SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).IsEnabled(Enabled).IsFocusable(true).ContentPadding(0)
        .ToolTipText(FText::FromString(AccessibleLabel))
        .AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::Custom,EAccessibleBehavior::Auto,false)).AccessibleText(FText::FromString(AccessibleLabel))
        .OnHovered_Lambda([Brush]{Brush->Hover(true);}).OnUnhovered_Lambda([Brush]{Brush->Hover(false);Brush->Press(false);})
        .OnPressed_Lambda([Brush]{Brush->Press(true);}).OnReleased_Lambda([Brush]{Brush->Press(false);})
        .OnClicked_Lambda([Call=MoveTemp(Callback)]{if(Call)Call();return FReply::Handled();})
        [SNew(SOverlay)
            +SOverlay::Slot()[Brush]
            +SOverlay::Slot().Padding(FMargin(10,7))[Label(MoveTemp(T),12,Primary?(HighContrast?FLinearColor::Black:Tone(251,244,224)):Ink,true)]];
    Brush->Observe(Button.ToSharedRef());return Button.ToSharedRef();
}
void SCompassManual::Build()
{
    // Only opening, or a real wide/compact layout boundary, rebuilds the shell.
    const float Gutter=Compact?10.f:24.f;
    const auto Binding=Compass::Folio::BindingGutter(Gutter*.5f);
    SAssignNew(Root,SVerticalBox);Root->SetEnabled(TAttribute<bool>::CreateLambda([this]{return !BindingCaptureId.IsSet();}));SAssignNew(Index,SVerticalBox);SAssignNew(Rows,SVerticalBox);SAssignNew(Notes,SVerticalBox);SAssignNew(Header,SVerticalBox);
    auto HeadLine=SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(50).HeightOverride(50)[SNew(SCompassSign,TEXT("Compass"),Pine,!ReduceMotion)]]
        + SHorizontalBox::Slot().FillWidth(1).Padding(12,0).VAlign(VAlign_Center)
        [SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("THE UNWRITTEN LANDS  /  COMPASS"))).Font(Type(10,true,TextScale,158)).ColorAndOpacity(Muted)]
            +SVerticalBox::Slot().AutoHeight()[Label(TEXT("The Field Manual"),32,Ink,true)]]
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(FrontDoor?TEXT("Title • local preferences"):Solo?TEXT("Solo visit • paused"):TEXT("Shared world • time continues"),11,Muted)];
    Header->AddSlot().AutoHeight()[HeadLine];
    Header->AddSlot().AutoHeight().Padding(0,4,0,8)[SNew(SCompassStroke,Pine.CopyWithNewOpacity(.78f),!ReduceMotion)];
    SAssignNew(SearchBox,SEditableTextBox).Style(&CompassEditableInk::Style(HighContrast)).Text(FText::FromString(Search)).ToolTipText(FText::FromString(TEXT("Find a setting, symptom or instrument")))
        .Font(Type(13,false,TextScale)).SelectAllTextWhenFocused(true).RevertTextOnEscape(true).OnTextChanged(this,&SCompassManual::OnSearchChanged).OnTextCommitted_Lambda([this](const FText& T,ETextCommit::Type C){if(C==ETextCommit::OnEnter&&Services->RememberSearch&&Category!=TEXT("Developer"))Services->RememberSearch(T.ToString());});
    auto Tools=SNew(SHorizontalBox)
        +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(0,0,8,0)
        [SNew(SOverlay)
         +SOverlay::Slot()[SearchBox.ToSharedRef()]
         +SOverlay::Slot().VAlign(VAlign_Center).Padding(FMargin(8,2))
            [SNew(STextBlock).Text(FText::FromString(TEXT("Find a setting, symptom or instrument..."))).Font(Type(13,false,TextScale)).ColorAndOpacity(Muted)
             .Visibility_Lambda([this]{return Search.IsEmpty()&&SearchBox&&!SearchBox->HasKeyboardFocus()&&!SearchBox->HasFocusedDescendants()?EVisibility::HitTestInvisible:EVisibility::Collapsed;})]];
    for(auto D:{Compass::Depth::Simple,Compass::Depth::Advanced,Compass::Depth::Expert})
    {
        Tools->AddSlot().AutoWidth().Padding(2,0).VAlign(VAlign_Center)
        [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this,D]{SetDepth(D);return FReply::Handled();})
            [SNew(SBorder).BorderImage(White()).Padding(FMargin(10,8)).BorderBackgroundColor_Lambda([this,D]{return Depth==D?Pine:PaperShade;})
                [SNew(STextBlock).Text(FText::FromString(DepthName(D))).Font(Type(12,true,TextScale)).ColorAndOpacity_Lambda([this,D]{return FSlateColor(Depth==D?(HighContrast?FLinearColor::Black:Paper):Ink);})]]];
    }
    Header->AddSlot().AutoHeight()[Tools];
    Header->AddSlot().AutoHeight().Padding(0,7,0,3)[Rule()];
    Root->AddSlot().AutoHeight().Padding(0,0,0,9)[Header.ToSharedRef()];
    SAssignNew(BodyScroll,SScrollBox).Orientation(Orient_Vertical)+SScrollBox::Slot()[Rows.ToSharedRef()];
    SAssignNew(NotesScroll,SScrollBox).Orientation(Orient_Vertical)+SScrollBox::Slot()[Notes.ToSharedRef()];
    if(Compact)
    {
        Root->AddSlot().AutoHeight().Padding(0,0,0,8)[Index.ToSharedRef()];
        auto Spread=SNew(SVerticalBox)+SVerticalBox::Slot().FillHeight(1)[BodyScroll.ToSharedRef()]
            +SVerticalBox::Slot().AutoHeight().Padding(0,5)[Action(TEXT("Field note · show / hide"),[this]{NotesExpanded=!NotesExpanded;NotesScroll->SetVisibility(NotesExpanded?EVisibility::Visible:EVisibility::Collapsed);})]
            +SVerticalBox::Slot().FillHeight(.68f)[NotesScroll.ToSharedRef()];
        NotesScroll->SetVisibility(NotesExpanded?EVisibility::Visible:EVisibility::Collapsed);
        Root->AddSlot().FillHeight(1)[Spread];
    }
    else
    {
        auto IndexScroll=SNew(SScrollBox).Orientation(Orient_Vertical)+SScrollBox::Slot()[Index.ToSharedRef()];
        Root->AddSlot().FillHeight(1)
        [SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(218*TextScale)[IndexScroll]]
            +SHorizontalBox::Slot().AutoWidth().Padding(float(Binding.EachSide),0)[SNew(SBox).WidthOverride(float(Binding.Art))[SNew(SCompassLeafGutter,PaperShade,Muted,Paper,HighContrast).Visibility(EVisibility::HitTestInvisible)]]
            +SHorizontalBox::Slot().FillWidth(1.24f)[BodyScroll.ToSharedRef()]
            +SHorizontalBox::Slot().AutoWidth().Padding(float(Binding.EachSide),0)[SNew(SBox).WidthOverride(float(Binding.Art))[SNew(SCompassLeafGutter,PaperShade,Muted,Paper,HighContrast).Visibility(EVisibility::HitTestInvisible)]]
            +SHorizontalBox::Slot().FillWidth(.87f)[NotesScroll.ToSharedRef()]];
    }
    Root->AddSlot().AutoHeight().Padding(0,6,0,4)[Rule()];
    auto Commands=SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Action(TEXT("Back"),[this]{RequestBack();})]
        +SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Action(TEXT("Undo"),[this]{Run(Services->Undo,TEXT("Undone in draft."));})]
        +SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)[Action(TEXT("Redo"),[this]{Run(Services->Redo,TEXT("Redone in draft."));})]
        +SHorizontalBox::Slot().FillWidth(1).Padding(8,0).VAlign(VAlign_Center)
            [SNew(STextBlock).Text_Lambda([this]{return FText::FromString(Pending()?FString::Printf(TEXT("%d pending · %s"),Pending(),*Status):Status.IsEmpty()?FString(TEXT("Current values")):Status);}).AutoWrapText(true).ColorAndOpacity(Muted).Font(Type(11,false,TextScale))]
        +SHorizontalBox::Slot().AutoWidth().Padding(0,0,6,0)[Action(TEXT("Discard"),[this]{Run(Services->Discard,TEXT("Draft cleared; active values unchanged."));})]
        +SHorizontalBox::Slot().AutoWidth()[Action(TEXT("Apply"),[this]{Run(Services->Apply,TEXT("Recorded · check effective readback."));},true)];
    Root->AddSlot().AutoHeight()[Commands];
    Root->AddSlot().AutoHeight().Padding(0,5,0,0)[Label(TEXT("↑ ↓ / D-pad   Focus    ← →   Adjust    PgUp/PgDn / LB/RB   Pages    C   Compare    Ctrl+F   Find    Esc / B   Back"),10,Muted)];
    const auto ExitPanel=SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Paper).Padding(FMargin(24,18))
        [SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Label(TEXT("Leave this draft?"),20,Ink,true)]
         +SVerticalBox::Slot().AutoHeight().Padding(0,8)[Label(TEXT("Your notes have unapplied changes. Apply through the owners, discard only the draft, or remain here."),13,Ink)]
         +SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Stay"),[this]{ExitPending=false;OwnerTarget.Reset();FocusManual();})]
            +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Discard"),[this]{ConfirmExit(false);})]
            +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Apply"),[this]{ConfirmExit(true);},true)]]];
    const auto BindingPanel=SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Paper).Padding(FMargin(24,18))
        [SNew(SVerticalBox)
         +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this]{const auto* D=BindingCaptureId.IsSet()?Definition(BindingCaptureId.GetValue()):nullptr;return FText::FromString(D?Str(D->Label):FString(TEXT("Primary key")));}).Font(Type(20,true,TextScale)).ColorAndOpacity(Ink)]
         +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text_Lambda([this]{return FText::FromString(BindingReview.Message);}).AutoWrapText(true).Font(Type(13,false,TextScale)).ColorAndOpacity(Ink)]
         +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text_Lambda([this]{return FText::FromString(BindingReview.Summary);}).AutoWrapText(true).Font(Type(15,true,TextScale)).ColorAndOpacity(Pine)]
         +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SNew(STextBlock).Text_Lambda([this]{return FText::FromString(BindingListening?TEXT("Press a physical key, or click here with the mouse button. Esc / F10 / controller B cancels."):TEXT("Stage the reviewed key(s), then use Apply to save. Cancel keeps the live keymap."));}).AutoWrapText(true).Font(Type(12,false,TextScale)).ColorAndOpacity(Muted)]
         +SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([this]{return !BindingListening&&BindingReview.Ready?EVisibility::Visible:EVisibility::Collapsed;})
            [SNew(SHorizontalBox)
             +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Cancel"),[this]{CancelBindingCapture();})]
             +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Stage reviewed keys"),[this]{StageCapturedBinding();},true)]]]];
    const bool AnimateOpening=!PaperOpened&&!ReduceMotion;PaperOpened=true;
    ChildSlot[SNew(SOverlay)
        +SOverlay::Slot()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.015f,0.02f,0.018f,.68f)).Padding(0)]
        +SOverlay::Slot().Padding(FMargin(Compact?12:34,Compact?12:27))
        [SNew(SOverlay)
            +SOverlay::Slot()[SNew(SCompassPaper,(FCompassPaperAppearance{Paper,PaperShade,Muted,Brass,HighContrast,AnimateOpening})).Visibility(EVisibility::HitTestInvisible)]
            +SOverlay::Slot().Padding(Gutter)[Root.ToSharedRef()]]
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).MaxDesiredWidth(560).Visibility_Lambda([this]{return ExitPending?EVisibility::Visible:EVisibility::Collapsed;})[ExitPanel]]
        +SOverlay::Slot()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(.02f,.03f,.02f,.66f)).Visibility_Lambda([this]{return BindingCaptureId.IsSet()?EVisibility::Visible:EVisibility::Collapsed;})
            .HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).MaxDesiredWidth(530)[BindingPanel]]]];
    BuildIndex();RefreshVisible(true);
}

void SCompassManual::BuildIndex()
{
    Index->ClearChildren();
    if(Compact)
    {
        Index->AddSlot().AutoHeight()[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth()[Action(TEXT("<"),[this]{MoveCategory(-1);})]
            +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(8,0)[Label(Category.IsEmpty()?TEXT("Index"):Category,16,Ink,true)]
            +SHorizontalBox::Slot().AutoWidth()[Action(TEXT(">"),[this]{MoveCategory(1);})]];
        Index->AddSlot().AutoHeight().Padding(0,3)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Pins"),[this]{SetFilter(EFilter::Pinned);},Filter==EFilter::Pinned)]
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Recent"),[this]{SetFilter(EFilter::Recent);},Filter==EFilter::Recent)]
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Modified"),[this]{SetFilter(EFilter::Modified);},Filter==EFilter::Modified)]
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Pending"),[this]{SetFilter(EFilter::Pending);},Filter==EFilter::Pending)]];
        Index->AddSlot().AutoHeight().Padding(0,3)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Display recovery"),[this]{OpenOwner(TEXT("Display"));})]
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Key bindings"),[this]{OpenOwner(TEXT("Controls"));})]
            +SHorizontalBox::Slot().Padding(1)[Action(TEXT("Owner pages"),[this]{OpenOwner(TEXT("Settings"));})]];
        return;
    }
    Index->AddSlot().AutoHeight().Padding(0,0,0,11)[SNew(STextBlock).Text(FText::FromString(TEXT("Index"))).Font(Type(21,true,TextScale,0,HighContrast,EFace::Script)).ColorAndOpacity(Muted)];
    for(const FString& C:Categories)
    {
        Index->AddSlot().AutoHeight().Padding(0,1)
        [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this,C]{SelectCategory(C);return FReply::Handled();})
            [SNew(SBorder).BorderImage(White()).Padding(FMargin(6,5)).BorderBackgroundColor_Lambda([this,C]{return Filter==EFilter::Category&&C==Category&&Search.IsEmpty()?Pine:PaperShade.CopyWithNewOpacity(.25f);})
                [SNew(SHorizontalBox)
                 +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(25*TextScale).HeightOverride(25*TextScale)[SNew(SCompassSign,C,Muted,false,TFunction<FLinearColor()>([this,C]{return Filter==EFilter::Category&&C==Category&&Search.IsEmpty()?(HighContrast?FLinearColor::Black:Paper):Muted;})).Visibility(EVisibility::HitTestInvisible)]]
                 +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(8,0)[SNew(STextBlock).Text(FText::FromString(C)).Font(Type(14,true,TextScale,0,HighContrast,EFace::Book)).AutoWrapText(true).ColorAndOpacity_Lambda([this,C]{return FSlateColor(Filter==EFilter::Category&&C==Category&&Search.IsEmpty()?(HighContrast?FLinearColor::Black:Paper):Ink);})]
                 +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(Type(15,true,TextScale)).ColorAndOpacity(Brass).Text_Lambda([this,C]{return Filter==EFilter::Category&&C==Category&&Search.IsEmpty()?FText::FromString(TEXT("›")):FText::GetEmpty();})]]]];
    }
    Index->AddSlot().AutoHeight().Padding(0,9)[Rule()];
    Index->AddSlot().AutoHeight().Padding(0,2)[Label(TEXT("Personal annotations"),11,Muted,true)];
    for(const auto& Entry:TArray<TPair<FString,EFilter>>{{TEXT("Pinned / quick settings"),EFilter::Pinned},{TEXT("Recently viewed"),EFilter::Recent},{TEXT("Modified values"),EFilter::Modified},{TEXT("Pending edits"),EFilter::Pending}})
    {
        const auto Name=Entry.Key;const auto Kind=Entry.Value;
        Index->AddSlot().AutoHeight().Padding(0,2)[SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).OnClicked_Lambda([this,Kind]{SetFilter(Kind);return FReply::Handled();})
            [SNew(SBorder).BorderImage(White()).Padding(FMargin(8,6)).BorderBackgroundColor_Lambda([this,Kind]{return Filter==Kind?Pine:PaperShade.CopyWithNewOpacity(.45f);})
             [SNew(STextBlock).Text(FText::FromString(Name)).Font(Type(12,false,TextScale)).ColorAndOpacity_Lambda([this,Kind]{return FSlateColor(Filter==Kind?(HighContrast?FLinearColor::Black:Paper):Ink);})]]];
    }
    Index->AddSlot().AutoHeight().Padding(0,9)[Rule()];
    // These retain owner-confirmation flows until the registry adapter can
    // perform the same preview/binding recovery, not an alternate store.
    Index->AddSlot().AutoHeight().Padding(0,2)[Action(TEXT("Display calibration / recovery"),[this]{OpenOwner(TEXT("Display"));})];
    Index->AddSlot().AutoHeight().Padding(0,2)[Action(TEXT("Input bindings / conflict capture"),[this]{OpenOwner(TEXT("Controls"));})];
    Index->AddSlot().AutoHeight().Padding(0,2)[Action(TEXT("All existing settings pages"),[this]{OpenOwner(TEXT("Settings"));})];
#if !UE_BUILD_SHIPPING
    Index->AddSlot().AutoHeight().Padding(0,2)[Action(TEXT("Developer field tools"),[this]{OpenOwner(TEXT("Developer"));})];
#endif
}
void SCompassManual::RefreshValues()
{
    if(!Services||!Services->Read)return;
    for(const auto& V:Visible)Cache[V.Id]=Services->Read(V.Id);
    if(Selected.IsSet())Cache[Selected.GetValue()]=Services->Read(Selected.GetValue());
}
void SCompassManual::RefreshVisible(bool RestoreScroll)
{
    if(RestoreScroll&&RefreshPresentation())return;
    if(!Services||!Services->Registry||!Services->Registry->Ready()){Rows->ClearChildren();Rows->AddSlot().AutoHeight()[Label(TEXT("The settings registry could not be validated. Existing owner settings remain available through the Index."),14,Warning)];return;}
    const float CurrentOffset=BodyScroll?BodyScroll->GetScrollOffset():0.f;Visible.Reset();Cache.clear();
    if(Category==TEXT("Developer")&&Filter==EFilter::Category&&Services->Inspect){Selected.Reset();BuildRows();BuildNotes();return;}
    if(!Search.IsEmpty())
    {
        const auto Hits=Services->Search?Services->Search(Search):Services->Registry->Search(Utf8(Search),Depth,75);
        for(const auto& H:Hits)Visible.Add({H.Setting,Str(H.Reason),H.BeyondView});
    }
    else if(Filter==EFilter::Pinned||Filter==EFilter::Recent)
    {
        const TArray<FString> Ids=Filter==EFilter::Pinned?(!ActivePinGroup.IsEmpty()&&Services->PinGroupFields?Services->PinGroupFields(ActivePinGroup):Services->Pins?Services->Pins():TArray<FString>()):(Services->Recent?Services->Recent():TArray<FString>());
        for(const auto& I:Ids)if(const auto* D=Definition(Utf8(I)))Visible.Add({D->Id,{},int32(D->Visibility)>int32(Depth)});
    }
    else
    {
        for(const auto& Pair:Services->Registry->All())
        {
            const auto& D=Pair.second;const bool Deep=int32(D.Visibility)>int32(Depth);
            if(Filter==EFilter::Category)
            {
                if(Str(D.Category)!=Category||(Deep&&(!RevealId.IsSet()||RevealId.GetValue()!=D.Id)))continue;
            }
            else if(Services->Read)
            {
                const auto R=Services->Read(D.Id);Cache[D.Id]=R;
                if(Filter==EFilter::Modified&&!R.Modified)continue;
                if(Filter==EFilter::Pending&&!R.Pending.IsSet())continue;
            }
            Visible.Add({D.Id,{},Deep});
        }
        // The canonical IDs stay stable; organize visible rows by authored subgroup.
        if(Filter==EFilter::Category)Visible.StableSort([this](const FVisible& A,const FVisible& B){const auto* DA=Definition(A.Id);const auto* DB=Definition(B.Id);return DA&&DB?DA->Subcategory<DB->Subcategory:false;});
    }
    if(!Selected.IsSet()||!Visible.ContainsByPredicate([this](const FVisible& V){return Selected.IsSet()&&V.Id==Selected.GetValue();}))
    {Selected.Reset();if(Visible.Num())Selected=Visible[0].Id;}
    RefreshValues();BuildRows();BuildNotes();
    if(BodyScroll&&RestoreScroll)BodyScroll->SetScrollOffset(CurrentOffset);
}
void SCompassManual::BuildRows()
{
    Rows->ClearChildren();RowWidgets.Reset();
    FString Heading=Search.IsEmpty()?Category:TEXT("Search results");
    if(Filter==EFilter::Pinned)Heading=TEXT("Bookmarks / quick settings");if(Filter==EFilter::Recent)Heading=TEXT("Recently viewed");if(Filter==EFilter::Modified)Heading=TEXT("Modified values");if(Filter==EFilter::Pending)Heading=TEXT("Pending edits");
    Rows->AddSlot().AutoHeight().Padding(4,0,4,4)[Label(Heading,25,Ink,true)];
    const bool InstrumentPage=Search.IsEmpty()&&Filter==EFilter::Category&&
        (Category==TEXT("Profiles")||Category==TEXT("Presets")||Category==TEXT("Change journal")||Category==TEXT("Laboratory")||Category==TEXT("Performance advisor")||Category==TEXT("World Creation")||Category==TEXT("World Rules")||Category==TEXT("Developer"));
    Rows->AddSlot().AutoHeight().Padding(4,0,4,8)[Label(InstrumentPage?TEXT("Field Manual / dedicated instrument"):FString::Printf(TEXT("%d entries / %s detail"),Visible.Num(),*DepthName(Depth)),11,Muted)];
    const bool DrawHeading=!ReduceMotion&&LastInkHeading!=Heading;LastInkHeading=Heading;
    Rows->AddSlot().AutoHeight().Padding(4,0,4,7)[SNew(SCompassStroke,Brass,DrawHeading)];
    if(Filter==EFilter::Category&&Category==TEXT("Developer")&&Services->Inspect){Rows->AddSlot().AutoHeight().Padding(4)[Label(TEXT("DEVELOPMENT ONLY / private values excluded / read only"),11,Pine,true)];for(const auto& Line:Services->Inspect(Search))Rows->AddSlot().AutoHeight().Padding(4,6)[Label(Line,12,Ink)];return;}
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("World Rules")){
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(TEXT("Current journey and authority"),17,Ink,true)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(WorldRuleStatus,14,Muted)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(TEXT("The current generator recipe is not a mutable graphics preference. Separate creation is admitted only through the ready solo owner. Existing physics and world systems retain their own laws; coordinated live law edits need every native consumer and an authoritative durable revision."),14,Muted)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Action(TEXT("Create a separate island"),[this]{OpenOwner(TEXT("Island creation"));},true,CanCreateIsland)];
        return;
    }
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("World Creation")){
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(TEXT("Create a new island"),17,Ink,true)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(TEXT("Choose a signed seed, radius, terrain relief and landscape preset. Review the actual generated sample before creating a separate saved arrival. Current journey, physics and prior waymarks are not edited."),14,Muted)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Action(TEXT("Open island creation"),[this]{OpenOwner(TEXT("Island creation"));},true,CanCreateIsland)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(TEXT("Survey a separate province"),17,Ink,true)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Label(CanSurvey?TEXT("Open your existing native survey and inspect the map before creating a journey. Compass does not alter the visited world or implicitly save a new one."):TEXT("Survey is available in an eligible ready solo province. Shared worlds, front-door and showcase sessions do not admit this operation."),14,Muted)];
        Rows->AddSlot().AutoHeight().Padding(4,7)[Action(TEXT("Open world survey"),[this]{OpenOwner(TEXT("World Creation"));},true,CanSurvey)];
        return;
    }
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("Laboratory")){Rows->AddSlot().AutoHeight().Padding(4)[CompassManualPages::Laboratory(Ink,Muted,PaperShade,Pine,TextScale)];return;}
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("Performance advisor")){if(CanFieldPerformance)Rows->AddSlot().AutoHeight().Padding(4)[Action(TEXT("Open field performance recorder"),[this]{OpenOwner(TEXT("Field performance"));})];Rows->AddSlot().AutoHeight().Padding(4)[CompassManualPages::Advisor(Services.ToSharedRef(),Ink,Muted,PaperShade,Pine,TextScale)];return;}
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("Change journal")){Rows->AddSlot().AutoHeight().Padding(4)[CompassManualPages::Journal(Services.ToSharedRef(),Ink,Muted,PaperShade,Pine,TextScale)];return;}
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("Profiles")){Rows->AddSlot().AutoHeight().Padding(4)[CompassManualPages::Profiles(Services.ToSharedRef(),Ink,Muted,PaperShade,Pine,TextScale)];return;}
    if(Search.IsEmpty()&&Filter==EFilter::Category&&Category==TEXT("Presets")){Rows->AddSlot().AutoHeight().Padding(4)[CompassManualPages::Presets(Services.ToSharedRef(),Ink,Muted,PaperShade,Pine,TextScale)];return;}
    if(Filter==EFilter::Pinned&&Search.IsEmpty()&&Services->PinGroupNames){
        Rows->AddSlot().AutoHeight().Padding(4,4)[Action(TEXT("All bookmarks"),[this]{ActivePinGroup.Reset();RefreshVisible(false);})];
        for(const auto& Group:Services->PinGroupNames())Rows->AddSlot().AutoHeight().Padding(4,2)[Action((ActivePinGroup==Group?TEXT("> "):TEXT("  "))+Group,[this,Group]{ActivePinGroup=Group;RefreshVisible(false);})];
        if(ActivePinGroup.IsEmpty()&&Selected.IsSet()&&Services->MovePin){
            Rows->AddSlot().AutoHeight().Padding(4,3)[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Move selected earlier"),[this]{if(!Selected.IsSet())return;const auto R=Services->MovePin(Selected.GetValue(),-1);SetStatus(R?TEXT("Bookmark order saved."):Str(R.Reason));RefreshVisible(true);})]
                +SHorizontalBox::Slot().Padding(2)[Action(TEXT("Move selected later"),[this]{if(!Selected.IsSet())return;const auto R=Services->MovePin(Selected.GetValue(),1);SetStatus(R?TEXT("Bookmark order saved."):Str(R.Reason));RefreshVisible(true);})]];
        }
        if(!ActivePinGroup.IsEmpty()&&Services->RemovePinGroup)Rows->AddSlot().AutoHeight().Padding(4,4)[Action(TEXT("Remove group (keep individual bookmarks)"),[this]{const auto R=Services->RemovePinGroup(ActivePinGroup);SetStatus(R?TEXT("Group removed."):Str(R.Reason));if(R)ActivePinGroup.Reset();RefreshVisible(false);})];
    }
    if(Filter==EFilter::Category&&Search.IsEmpty()&&Visible.Num()&&Services->SaveCategoryPins){
        if(Services->Pins&&Services->Pins().ContainsByPredicate([this](const FString& Id){const auto* D=Definition(Utf8(Id));return D&&Str(D->Category)==Category;}))
            Rows->AddSlot().AutoHeight().Padding(4,3)[Action(TEXT("Save category's bookmarks as group"),[this]{const auto R=Services->SaveCategoryPins(Category,Category);SetStatus(R?TEXT("Category bookmark group saved."):Str(R.Reason));})];
    }
    if(Filter==EFilter::Pending&&Services->PendingGroups&&Services->ApplyGroup){
        const auto Groups=Services->PendingGroups();
        if(Groups.Num()>1)Rows->AddSlot().AutoHeight().Padding(4,5)[Label(TEXT("Review and apply separate activation groups. Other drafts remain intact."),13,Warning,true)];
        for(const auto& Group:Groups)Rows->AddSlot().AutoHeight().Padding(4,3)[Action(FString::Printf(TEXT("Apply %d / %s"),Group.Ids.Num(),*TimingName(Group.Activation)),[this,Group]{const auto R=Services->ApplyGroup(Group.Ids);SetStatus(R?TEXT("Reviewed group applied."):Str(R.Reason));RefreshVisible(true);})];
    }
    if(Filter==EFilter::Recent&&Services->ClearLocalHistory)Rows->AddSlot().AutoHeight().Padding(4,2)[Action(TEXT("Clear local history"),[this]{const auto R=Services->ClearLocalHistory();RefreshVisible(false);SetStatus(R?TEXT("Local history cleared."):Str(R.Reason));})];
    if(!Visible.Num())
    {
        Rows->AddSlot().AutoHeight().Padding(4,16)[Label(Search.IsEmpty()?TEXT("No entries in this view. Choose a different depth or page."):TEXT("No matching registered setting. Try a shorter symptom or a technical term."),14,Muted)];
        return;
    }
    FString PreviousGroup;
    for(const auto& E:Visible)
    {
        const auto* D=Definition(E.Id);if(!D)continue;
        const FString Group=Search.IsEmpty()&&Filter==EFilter::Category?Str(D->Subcategory):Str(D->Category);
        if(Group!=PreviousGroup)
        {
            PreviousGroup=Group;
            if(!Group.IsEmpty())Rows->AddSlot().AutoHeight().Padding(5,10,4,3)
                [SNew(SHorizontalBox)
                 +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Group,15,Pine,true)]
                 +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(10,4,0,0)[Rule()]];
        }
        auto W=Row(E);RowWidgets.Add(Str(E.Id),W);Rows->AddSlot().AutoHeight().Padding(3,1)[W];
    }
}
TSharedRef<SWidget> SCompassManual::Row(const FVisible& Entry)
{
    const auto* D=Definition(Entry.Id);check(D);const auto Id=Entry.Id;
    const bool Beyond=Entry.Deeper;
    auto Left=SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Label(Str(D->Label),14,Ink,true)]
        +SVerticalBox::Slot().AutoHeight().Padding(0,2)[SNew(STextBlock).Text_Lambda([this,Id]{return FieldState(Id);}).ColorAndOpacity_Lambda([this,Id]{return FSlateColor(Value(Id).Pending.IsSet()?Warning:Muted);}).Font(Type(10,false,TextScale))];
    if(!Entry.SearchReason.IsEmpty())Left->AddSlot().AutoHeight().Padding(0,2)[Label(Entry.SearchReason+TEXT(" · ")+Str(D->Category)+TEXT(" / ")+Str(D->Subcategory)+(Beyond?TEXT(" · deeper setting"):TEXT("")),10,Muted)];
    auto Contents=SNew(SHorizontalBox)
        +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
        [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(FMargin(7,4)).IsFocusable(true)
          .AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::Custom,EAccessibleBehavior::Auto,false))
          .AccessibleText_Lambda([this,Id]{const auto* Def=Definition(Id);return FText::FromString((Def?Str(Def->Label):Str(Id))+TEXT(", ")+ValueText(Id).ToString()+TEXT(", ")+FieldState(Id).ToString());})
          .OnClicked_Lambda([this,Id]{Select(Id);FocusManual();return FReply::Handled();})[Left]]
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7,4)[Control(*D)];
    return SNew(SBorder).BorderImage(White()).Padding(FMargin(0,2)).BorderBackgroundColor_Lambda([this,Id]{return Selected.IsSet()&&Selected.GetValue()==Id?PaperShade.CopyWithNewOpacity(HighContrast?.75f:1.f):FLinearColor::Transparent;})
        [SNew(SHorizontalBox)
         +SHorizontalBox::Slot().AutoWidth()
            [SNew(SBox).WidthOverride(3)[SNew(SBorder).Padding(0).BorderImage(White()).BorderBackgroundColor_Lambda([this,Id]{return Selected.IsSet()&&Selected.GetValue()==Id?Pine:FLinearColor::Transparent;})]]
         +SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Contents]+SVerticalBox::Slot().AutoHeight()[Rule()]]];
}

TSharedRef<SWidget> SCompassManual::Control(const Compass::Definition& D)
{
    const auto Id=D.Id;const auto& R=Value(Id);
    if(D.Type==Compass::Kind::Binding)
        return Action(TEXT("Capture binding"),[this,Id]{Select(Id);BeginBindingCapture(Id);},false,R.Available&&!!Services->ReviewBinding);
    if(D.Activation==Compass::Timing::ConfirmedPreview)
    {
        const FString Owner=Str(D.Category);
        return Action(TEXT("Preview safely ›"),[this,Owner,Id]{Select(Id);OpenOwner(Owner);},false,!!Services->OpenOwnerPage);
    }
    if(!R.Available||!Shown(Id).IsSet())return Label(TEXT("—"),13,Muted,true);
    if(D.Type==Compass::Kind::Boolean)
        return SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0)
            .AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::Custom,EAccessibleBehavior::Auto,false))
            .AccessibleText_Lambda([this,Id]{const auto* Def=Definition(Id);return FText::FromString((Def?Str(Def->Label):Str(Id))+TEXT(", ")+ValueText(Id).ToString());})
            .OnClicked_Lambda([this,Id]{Select(Id);Adjust(1);return FReply::Handled();})
            [SNew(SBorder).BorderImage(White()).Padding(FMargin(11,7)).BorderBackgroundColor_Lambda([this,Id]{const auto V=Shown(Id);return V.IsSet()&&std::get_if<bool>(&V.GetValue())&&std::get<bool>(V.GetValue())?Pine:PaperShade;})
             [SNew(STextBlock).Text_Lambda([this,Id]{const auto V=Shown(Id);return FText::FromString(V.IsSet()&&std::get_if<bool>(&V.GetValue())&&std::get<bool>(V.GetValue())?TEXT("✓  On"):TEXT("○  Off"));}).Font(Type(12,true,TextScale)).ColorAndOpacity_Lambda([this,Id]{const auto V=Shown(Id);return FSlateColor(V.IsSet()&&std::get_if<bool>(&V.GetValue())&&std::get<bool>(V.GetValue())?(HighContrast?FLinearColor::Black:Paper):Ink);})]];
    if(D.Type==Compass::Kind::Enumeration)
    {
        if(D.Choices.size()<=3)
        {
            auto Group=SNew(SHorizontalBox);
            for(const auto& Choice:D.Choices)
                Group->AddSlot().AutoWidth().Padding(1,0)[SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0)
                    .AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::Custom,EAccessibleBehavior::Auto,false))
                    .AccessibleText_Lambda([this,Id,Choice]{const auto* Def=Definition(Id);const auto V=Shown(Id);return FText::FromString((Def?Str(Def->Label):Str(Id))+TEXT(", ")+Str(Choice)+(V.IsSet()&&V.GetValue()==Compass::Value(Choice)?TEXT(", selected"):TEXT("")));})
                    .OnClicked_Lambda([this,Id,Choice]{Select(Id);SetValue(Id,Choice);return FReply::Handled();})
                    [SNew(SBorder).BorderImage(White()).Padding(FMargin(7,6)).BorderBackgroundColor_Lambda([this,Id,Choice]{const auto V=Shown(Id);return V.IsSet()&&V.GetValue()==Compass::Value(Choice)?Pine:PaperShade;})
                        [SNew(STextBlock).Text(FText::FromString(Str(Choice))).Font(Type(11,true,TextScale)).ColorAndOpacity_Lambda([this,Id,Choice]{const auto V=Shown(Id);return FSlateColor(V.IsSet()&&V.GetValue()==Compass::Value(Choice)?(HighContrast?FLinearColor::Black:Paper):Ink);})]]];
            return Group;
        }
        return SNew(SHorizontalBox)+SHorizontalBox::Slot().AutoWidth()[Action(TEXT("‹"),[this,Id]{Select(Id);Adjust(-1);})]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(5,0)[SNew(STextBlock).Text_Lambda([this,Id]{return ValueText(Id);}).Font(Type(12,true,TextScale)).ColorAndOpacity(Pine)]
            +SHorizontalBox::Slot().AutoWidth()[Action(TEXT("›"),[this,Id]{Select(Id);Adjust(1);})];
    }
    if((D.Type==Compass::Kind::Integer||D.Type==Compass::Kind::Number)&&D.Limits)
    {
        const auto L=*D.Limits;
        // Numeric entry and precise steps share the same canonical value.
        // Units differing from canonical storage require an admitted converter;
        // until then expose the storage quantity explicitly, never mislabel it.
        const auto Unit=DisplayUnit(D);
        auto NumberText=[this,Id]{const auto V=Shown(Id);const auto* Def=Definition(Id);return FText::FromString(V.IsSet()&&Def?FString::Printf(TEXT("%.*f"),Def->Limits?int32(Def->Limits->Precision):0,DisplayNumber(Numeric(V.GetValue()),*Def)):FString());};
        auto Box=SNew(SHorizontalBox)
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Action(TEXT("−"),[this,Id]{Select(Id);Adjust(-1);})]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(3,0)
              [SNew(SBox).WidthOverride(55*TextScale)[SNew(SEditableTextBox).Style(&CompassEditableInk::Style(HighContrast)).Font(Type(12,true,TextScale)).Text_Lambda(NumberText).SelectAllTextWhenFocused(true).RevertTextOnEscape(true)
                .AccessibleText(FText::FromString(Str(D.Label)+TEXT(" / ")+Str(Unit)))
                .OnTextCommitted_Lambda([this,Id](const FText& Text,ETextCommit::Type Commit){EnterNumeric(Id,Text,Commit);})]]
            +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Label(Str(Unit),10,Muted)]
            +SHorizontalBox::Slot().AutoWidth().Padding(3,0).VAlign(VAlign_Center)[Action(TEXT("+"),[this,Id]{Select(Id);Adjust(1);})];
        // Pointer drag is ephemeral until released, so an undo is one edit,
        // not an unbounded history of every intermediate cursor sample.
        const auto Fraction=[this,Id,L]{const auto V=Shown(Id);return V.IsSet()&&L.Maximum>L.Minimum?float(FMath::Clamp((Numeric(V.GetValue())-L.Minimum)/(L.Maximum-L.Minimum),0.,1.)):0.f;};
        const auto Gauge=SNew(SCompassSliderInk,Fraction,Pine,Muted,HighContrast);Gauge->SetVisibility(EVisibility::HitTestInvisible);
        return SNew(SVerticalBox)+SVerticalBox::Slot().AutoHeight()[Box]
            +SVerticalBox::Slot().AutoHeight().Padding(3,4,3,2)
            [SNew(SBox).WidthOverride(Compact?124:170)
              [SNew(SOverlay)
              +SOverlay::Slot()[Gauge]
              +SOverlay::Slot()[SNew(SSlider).Style(&InstrumentSliderStyle()).IsFocusable(false).IndentHandle(false).StepSize(float(L.Step/FMath::Max(L.Maximum-L.Minimum,1.e-9)))
              .SliderBarColor(FLinearColor::Transparent).SliderHandleColor(Pine)
              .Value_Lambda(Fraction)
              .OnMouseCaptureBegin_Lambda([this,Id]{Select(Id);SliderDragId=Id;SliderDragValue=Shown(Id);})
              .OnMouseCaptureEnd_Lambda([this,Id,Gauge]{Gauge->Invalidate(EInvalidateWidgetReason::Paint);if(SliderDragId.IsSet()&&SliderDragId.GetValue()==Id){const auto V=SliderDragValue;SliderDragId.Reset();SliderDragValue.Reset();if(V.IsSet())SetValue(Id,V.GetValue());}})
              .OnValueChanged_Lambda([this,Id,L,Gauge](float F){if(!SliderDragId.IsSet()||SliderDragId.GetValue()!=Id)return;const auto* Def=Definition(Id);if(Def){SliderDragValue=Quantized(*Def,L.Minimum+F*(L.Maximum-L.Minimum));Gauge->Invalidate(EInvalidateWidgetReason::Paint);}})]]];
    }
    if(D.Type==Compass::Kind::Text)
        return SNew(SBox).WidthOverride(165*TextScale)[SNew(SEditableTextBox).Style(&CompassEditableInk::Style(HighContrast)).Text_Lambda([this,Id]{return ValueText(Id);}).RevertTextOnEscape(true).OnTextCommitted_Lambda([this,Id](const FText& T,ETextCommit::Type C){if(C!=ETextCommit::OnCleared)SetValue(Id,Utf8(T.ToString()));})];
    // Structured owner paths may have additional validation and permission
    // checks. Do not manufacture a lossy generic JSON editor.
    return Action(TEXT("Inspect value ›"),[this,Id]{Select(Id);Technical=true;BuildNotes();},false,true);
}

void SCompassManual::BuildNotes()
{
    Notes->ClearChildren();
    Notes->AddSlot().AutoHeight().Padding(4,0,4,7)[SNew(STextBlock).Text(FText::FromString(TEXT("Field notes"))).Font(Type(21,true,TextScale,0,HighContrast,EFace::Script)).ColorAndOpacity(Muted)];
    if(!Selected.IsSet()){
        FString Text=TEXT("Choose a setting to read its field note.");
        if(Search.IsEmpty()&&Filter==EFilter::Category){
            if(Category==TEXT("World Creation"))Text=TEXT("The native island creation owner supports signed seed, radius, relief, presets, review and unique saved arrival. Province survey remains a separate temporary exploration.");
            if(Category==TEXT("Laboratory"))Text=TEXT("Theory studies are separate from the private Workshop specimen, which executes the production Ingenuity solver in memory only. No live world or saved rule is changed. Copied-world experiments are not yet admitted.");
            if(Category==TEXT("Performance advisor"))Text=TEXT("Observatory evidence belongs to the recorded scene. Engine and display frame rates differ. Suggestions are staged only; protect lighting and review the real result.");
            if(Category==TEXT("Change journal"))Text=TEXT("Review earlier transactions and category defaults. Every reversal is a proposed change applied only after review through native owners.");
            if(Category==TEXT("Profiles"))Text=TEXT("Archive personal settings locally, compare exact recorded values, or stage reviewed differences. Independent native profile activation requires a future owner contract.");
            if(Category==TEXT("Presets"))Text=TEXT("Your local modules keep immutable revisions. Capture saved or staged values, compare fields, and choose what to apply. Protected fields remain intact; portable transfers require review.");
        }
        Notes->AddSlot().AutoHeight().Padding(4,10)[Label(Text,15,Ink,true)];return;}
    const auto Id=Selected.GetValue();const auto* D=Definition(Id);if(!D)return;const auto R=Value(Id);
    const bool NewNote=!LastNotesArt.IsSet()||LastNotesArt.GetValue()!=Id;
    if(NewNote&&NotesScroll)NotesScroll->SetScrollOffset(0.f);
    const bool DrawNote=!ReduceMotion&&NewNote;LastNotesArt=Id;
    Notes->AddSlot().AutoHeight().Padding(4,0,4,7)[SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(49*TextScale).HeightOverride(49*TextScale)[SNew(SCompassSign,Str(D->Category),Pine,DrawNote)]]
        +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(9,0)[Label(Str(D->Label),19,Ink,true)]];
    Notes->AddSlot().AutoHeight().Padding(4,0,4,9)[SNew(SCompassStroke,Brass,DrawNote)];
    // Keep the commonly used field actions ahead of long Expert notes.
    Notes->AddSlot().AutoHeight().Padding(4,8)[Rule()];
    auto Actions=SNew(SHorizontalBox)
        + SHorizontalBox::Slot().Padding(2)[Action(R.Pinned?TEXT("Unpin"):TEXT("Pin"),[this,Id]{if(Services->TogglePin){const auto Result=Services->TogglePin(Id);SetStatus(Result?TEXT("Bookmark updated."):Str(Result.Reason));RefreshValues();BuildNotes();}},false,D->QuickAccess&&!!Services->TogglePin)]
        + SHorizontalBox::Slot().Padding(2)[Action(R.Protected?TEXT("Unprotect"):TEXT("Protect"),[this,Id]{if(Services->ToggleProtect){const auto Result=Services->ToggleProtect(Id);SetStatus(Result?TEXT("Preset protection updated."):Str(Result.Reason));RefreshValues();BuildNotes();}},false,D->LockEligible&&!!Services->ToggleProtect)]
        + SHorizontalBox::Slot().Padding(2)[Action(TEXT("Reset field"),[this,Id]{if(Services->Reset){const auto Result=Services->Reset(Id);SetStatus(Result?TEXT("Factory value in draft."):Str(Result.Reason));RefreshValues();BuildNotes();}},false,R.Available&&!!Services->Reset)];
    Notes->AddSlot().AutoHeight().Padding(4,0,4,5)[Actions];
    if(R.HasInherited&&Services->ResetInherited)Notes->AddSlot().AutoHeight().Padding(4,1)[Action(TEXT("Restore inherited preset value"),[this,Id]{const auto Result=Services->ResetInherited(Id);SetStatus(Result?TEXT("Inherited preset value in draft."):Str(Result.Reason));RefreshValues();BuildNotes();},false,R.Available)];
    Notes->AddSlot().AutoHeight().Padding(4,1)
        [SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0)
         .OnPressed_Lambda([this]{BeginCompare();}).OnReleased_Lambda([this]{EndCompare();}).IsEnabled(D->Previewable&&R.Pending.IsSet()&&!!Services->Compare)
            [SNew(SBorder).BorderImage(White()).BorderBackgroundColor(PaperShade).Padding(FMargin(9,7))[Label(TEXT("Hold to compare the actual scene"),12,Ink,true)]]];
    Notes->AddSlot().AutoHeight().Padding(4,0,4,11)[Label(Str(D->Description),14,Ink)];
    auto Paragraph=[this](FString Heading,FString Text,FLinearColor Color=FLinearColor::Transparent){if(Text.IsEmpty())return;Notes->AddSlot().AutoHeight().Padding(4,7,4,2)[Label(Heading.ToUpper(),10,Pine,true)];Notes->AddSlot().AutoHeight().Padding(4,0,4,7)[Label(MoveTemp(Text),12,Color)];};
    auto Pair=[&](FString Name,const TOptional<Compass::Value>& V){if(!V.IsSet())return;Paragraph(MoveTemp(Name),FormatValue(V.GetValue(),*D),Ink);};
    Pair(TEXT("Effective now"),R.Effective);Pair(TEXT("Saved request"),R.Requested);Pair(TEXT("Unapplied proposal"),R.Pending);
    if(D->Limits&&(D->Type==Compass::Kind::Integer||D->Type==Compass::Kind::Number)&&D->Limits->Maximum>D->Limits->Minimum){
        const auto Range=*D->Limits;
        const auto Position=[&](const TOptional<Compass::Value>& V)->TOptional<float>{
            if(!V.IsSet())return {};const double N=Numeric(V.GetValue());if(!std::isfinite(N))return {};
            return float(FMath::Clamp((N-Range.Minimum)/(Range.Maximum-Range.Minimum),0.,1.));};
        const FCompassMeasure Plate{Position(R.Effective),Position(R.Requested),Position(R.Pending),Position(TOptional<Compass::Value>(D->Default))};
        Notes->AddSlot().AutoHeight().Padding(4,9,4,1)[Label(TEXT("MEASUREMENT PLATE / CANONICAL RANGE"),10,Pine,true)];
        Notes->AddSlot().AutoHeight().Padding(4,0)[SNew(SCompassMeasurePlate,Plate,Ink,Muted,Pine,Warning)];
        Notes->AddSlot().AutoHeight().Padding(4,1)[Label(TEXT("Circle: effective / square: saved / triangle: pending / tick: factory. Missing values leave their row blank."),10,Muted)];
    }
    Paragraph(TEXT("Recommended"),D->Recommended?FormatValue(*D->Recommended,*D)+TEXT(" · ")+Str(D->Recommendation):Str(D->Recommendation));
    if(!R.Available||!R.Restriction.IsEmpty())Paragraph(TEXT("Availability"),R.Restriction.IsEmpty()?TEXT("The native owner has not admitted this setting in this session."):R.Restriction,Warning);
    Paragraph(TEXT("Application"),TimingName(D->Activation)+TEXT(" · ")+ScopeName(D->Storage)+TEXT(" · ")+Str(D->Owner));
    if(D->Experimental)Paragraph(TEXT("Experimental world law"),TEXT("Requires an authorized, isolated experiment. Visibility in Expert never changes physical behavior."),Warning);
    Notes->AddSlot().AutoHeight().Padding(4,4,4,4)[Action(Technical?TEXT("Fold technical note"):TEXT("Unfold technical note"),[this]{Technical=!Technical;BuildNotes();})];
    if(Technical||Depth==Compass::Depth::Expert)
    {
        Paragraph(TEXT("Increase"),Str(D->Increase));Paragraph(TEXT("Decrease"),Str(D->Decrease));Paragraph(TEXT("Performance & evidence"),Str(D->Cost));
        Paragraph(TEXT("Factory reference"),FormatValue(D->Default,*D));if(D->Realistic)Paragraph(TEXT("Realistic reference"),FormatValue(*D->Realistic,*D));
        if(D->Limits)Paragraph(TEXT("Range / precision"),FString::Printf(TEXT("%g to %g · %g step · %s"),D->Limits->Minimum,D->Limits->Maximum,D->Limits->Step,*Str(D->StorageUnit)));
        Paragraph(TEXT("Source"),R.Source.IsEmpty()?TEXT("Owner readback or requested layer"):R.Source);Paragraph(TEXT("Example"),Str(D->Example));Paragraph(TEXT("Engineering context"),Str(D->Diagram));
        if(!R.Help.IsEmpty())Paragraph(TEXT("Owner note"),R.Help);
        if(!D->RequiredCapability.empty())Paragraph(TEXT("Requires"),Str(D->RequiredCapability));
        if(!D->Dependencies.empty()){TArray<FString>A;for(const auto& E:D->Dependencies)A.Add(Str(E.Setting));Paragraph(TEXT("Dependencies"),FString::Join(A,TEXT(" · ")));}
        for(const auto& Related:D->Related)if(const auto* Other=Definition(Related))Notes->AddSlot().AutoHeight().Padding(4,1)[Action(TEXT("Related › ")+Str(Other->Label),[this,Related]{const auto* RDef=Definition(Related);if(!RDef)return;RevealId=Related;SelectCategory(Str(RDef->Category));Select(Related,true);})];
    }
    if(D->Experimental&&Services->RestoreRealistic)Notes->AddSlot().AutoHeight().Padding(4,5)[Action(TEXT("Restore realistic physics"),[this]{Run(Services->RestoreRealistic,TEXT("Realistic values proposed; review and Apply."));},false,R.Available)];
}

void SCompassManual::SelectCategory(FString InCategory)
{
    EndCompare();if(BodyScroll)ScrollByCategory.Add(Category,BodyScroll->GetScrollOffset());
    Category=MoveTemp(InCategory);ActiveCategory=FMath::Max(0,Categories.IndexOfByKey(Category));Filter=EFilter::Category;
    if(!Search.IsEmpty()){Search.Reset();if(SearchBox)SearchBox->SetText(FText::GetEmpty());}
    // The rare related-field reveal does not silently raise persistent depth.
    if(RevealId.IsSet())if(const auto* D=Definition(RevealId.GetValue());!D||Str(D->Category)!=Category)RevealId.Reset();
    Selected.Reset();BuildIndex();RefreshVisible(false);if(BodyScroll)BodyScroll->SetScrollOffset(ScrollByCategory.FindRef(Category));FocusManual();
}
void SCompassManual::Select(const Compass::Id& Id,bool Scroll)
{
    if(!Definition(Id))return;
    if(Selected.IsSet()&&Selected.GetValue()==Id){if(Scroll)if(auto* W=RowWidgets.Find(Str(Id));W&&BodyScroll)BodyScroll->ScrollDescendantIntoView(*W,true);return;}
    EndCompare();Selected=Id;if(Services->Visit)Services->Visit(Id);if(Services->Read)Cache[Id]=Services->Read(Id);
    if(Compact){NotesExpanded=true;if(NotesScroll)NotesScroll->SetVisibility(EVisibility::Visible);}
    BuildNotes();if(Scroll)if(auto* W=RowWidgets.Find(Str(Id));W&&BodyScroll)BodyScroll->ScrollDescendantIntoView(*W,true);Invalidate(EInvalidateWidgetReason::Paint);
}
void SCompassManual::MoveRow(int32 Direction)
{
    if(!Visible.Num())return;
    const int32 I=Visible.IndexOfByPredicate([this](const FVisible& V){return Selected.IsSet()&&V.Id==Selected.GetValue();});
    Select(Visible[(I<0?0:(I+Direction+Visible.Num())%Visible.Num())].Id,true);
}
void SCompassManual::MoveCategory(int32 Direction)
{if(Categories.Num())SelectCategory(Categories[(ActiveCategory+Direction+Categories.Num())%Categories.Num()]);}
void SCompassManual::Adjust(int32 Direction,bool Coarse)
{
    if(!Selected.IsSet()||ExitPending)return;const auto Id=Selected.GetValue();const auto* D=Definition(Id);const auto V=Shown(Id);
    if(!D||!V.IsSet())return;if(!Value(Id).Available){SetStatus(Value(Id).Restriction);return;}
    if(D->Type==Compass::Kind::Binding){BeginBindingCapture(Id);return;}
    if(D->Activation==Compass::Timing::ConfirmedPreview){OpenOwner(Str(D->Category));return;}
    if(const auto* B=std::get_if<bool>(&V.GetValue())){SetValue(Id,!*B);return;}
    if(D->Type==Compass::Kind::Enumeration&&!D->Choices.empty())
    {
        const auto* Current=std::get_if<std::string>(&V.GetValue());const auto I=Current?std::find(D->Choices.begin(),D->Choices.end(),*Current):D->Choices.end();
        const int32 N=static_cast<int32>(D->Choices.size());const int32 At=I==D->Choices.end()?0:static_cast<int32>(I-D->Choices.begin());SetValue(Id,D->Choices[(At+Direction+N)%N]);return;
    }
    if((D->Type==Compass::Kind::Integer||D->Type==Compass::Kind::Number)&&D->Limits)
        SetValue(Id,Quantized(*D,Numeric(V.GetValue())+Direction*D->Limits->Step*(Coarse?5.:1.)));
}
void SCompassManual::SetValue(const Compass::Id& Id,Compass::Value New)
{
    if(!Services->Edit||!Value(Id).Available)return;EndCompare();const auto* D=Definition(Id);if(!D)return;
    const auto Check=Services->Registry->ValidateValue(Id,New);if(!Check){SetStatus(Str(Check.Reason));return;}
    const auto R=Services->Edit(Id,MoveTemp(New));SetStatus(R?TEXT("Proposed · Apply to activate."):Str(R.Reason));
    RefreshValues();BuildNotes();Invalidate(EInvalidateWidgetReason::Paint);
}
void SCompassManual::EnterNumeric(const Compass::Id& Id,const FText& Text,ETextCommit::Type Commit)
{
    if(Commit==ETextCommit::OnCleared)return;
    const auto* D=Definition(Id);const auto V=Shown(Id);if(!D||!D->Limits||!V.IsSet())return;
    const FString S=Text.ToString().TrimStartAndEnd();double Value=0.;
    // Preserve exact canonical value when rounded display text was not edited.
    const FString Existing=FString::Printf(TEXT("%.*f"),int32(D->Limits->Precision),DisplayNumber(Numeric(V.GetValue()),*D));
    if(S==Existing)return;
    const auto Unit=DisplayUnit(*D);
    if(!D->StorageUnit.empty()&&Compass::Units::Compatible(D->StorageUnit,Unit)){
        const Compass::Units::QuantityEdit Edit{D->StorageUnit,Unit,Numeric(V.GetValue()),Utf8(S),true};
        const auto Parsed=Edit.Interpret();if(!Parsed){SetStatus(TEXT("Invalid quantity or incompatible unit."));return;}Value=*Parsed;
    }else if(!LexTryParseString(Value,*S)){SetStatus(TEXT("Invalid number."));return;}
    if(!FMath::IsFinite(Value)||Value<D->Limits->Minimum||Value>D->Limits->Maximum){SetStatus(TEXT("Outside the admitted range. Previous value preserved."));return;}
    Select(Id);SetValue(Id,Quantized(*D,Value));
}
void SCompassManual::OnSearchChanged(const FText& Query)
{const FString New=Query.ToString().Left(256);if(New==Search)return;EndCompare();Search=New;RevealId.Reset();RefreshVisible(false);if(BodyScroll)BodyScroll->SetScrollOffset(0.f);}
void SCompassManual::SetDepth(Compass::Depth D)
{if(Depth==D)return;EndCompare();Depth=D;RevealId.Reset();if(Services->SetDepth)Services->SetDepth(D);RefreshVisible(false);SetStatus(TEXT("Presentation depth changed · setting values unchanged."));FocusManual();}
void SCompassManual::SetFilter(EFilter F)
{EndCompare();ActivePinGroup.Reset();Filter=F;RevealId.Reset();Search.Reset();if(SearchBox)SearchBox->SetText(FText::GetEmpty());Selected.Reset();BuildIndex();RefreshVisible(false);if(BodyScroll)BodyScroll->SetScrollOffset(0.f);FocusManual();}
void SCompassManual::SetStatus(FString Message){Status=MoveTemp(Message);Invalidate(EInvalidateWidgetReason::Paint);}
void SCompassManual::Run(TFunction<Compass::Result()>& Action,const FString& Success)
{EndCompare();if(!Action){SetStatus(TEXT("Not admitted in this session."));return;}const auto R=Action();SetStatus(R?(R.Reason.empty()?Success:Str(R.Reason)):Str(R.Reason));if(!R&&Services->PendingGroups&&Services->PendingGroups().Num()>1)SetFilter(EFilter::Pending);else RefreshVisible(true);FocusManual();}
void SCompassManual::RequestBack()
{EndCompare();if(ExitPending){ExitPending=false;OwnerTarget.Reset();FocusManual();return;}if(Pending()){ExitPending=true;OwnerTarget.Reset();Invalidate(EInvalidateWidgetReason::Layout);return;}if(Services->Close)Services->Close();}
void SCompassManual::OpenOwner(FString Name)
{EndCompare();if(!Services->OpenOwnerPage)return;if(Pending()){OwnerTarget=MoveTemp(Name);ExitPending=true;Invalidate(EInvalidateWidgetReason::Layout);return;}Services->OpenOwnerPage(Name);}
void SCompassManual::ConfirmExit(bool Apply)
{
    EndCompare();auto& Action=Apply?Services->Apply:Services->Discard;if(!Action)return;
    const auto R=Action();if(!R){SetStatus(Str(R.Reason));ExitPending=false;OwnerTarget.Reset();if(Services->PendingGroups&&Services->PendingGroups().Num()>1)SetFilter(EFilter::Pending);else{RefreshValues();BuildNotes();}return;}
    const FString Target=OwnerTarget;ExitPending=false;OwnerTarget.Reset();if(!Target.IsEmpty()&&Services->OpenOwnerPage)Services->OpenOwnerPage(Target);else if(Services->Close)Services->Close();
}
void SCompassManual::BeginCompare()
{
    if(CompareId.IsSet()||!Selected.IsSet()||!Services->Compare)return;const auto Id=Selected.GetValue();const auto* D=Definition(Id);if(!D||!D->Previewable)return;
    const auto R=Services->Compare(Id,true);if(R){CompareId=Id;SetRenderOpacity(0.f);SetStatus(TEXT("Comparing · release to restore the prior actual value."));}else SetStatus(Str(R.Reason));
}
void SCompassManual::EndCompare()
{
    if(!CompareId.IsSet())return;const auto Id=CompareId.GetValue();CompareId.Reset();CompareKey=false;SetRenderOpacity(1.f);
    if(Services&&Services->Compare){const auto R=Services->Compare(Id,false);SetStatus(R?TEXT("Comparison restored."):Str(R.Reason));}
}
void SCompassManual::BeginBindingCapture(const Compass::Id& Id)
{
    if(ExitPending||BindingCaptureId.IsSet()||!Services->ReviewBinding||!Services->StageBinding)return;
    const auto* D=Definition(Id);if(!D||D->Type!=Compass::Kind::Binding||!Value(Id).Available){SetStatus(TEXT("This local binding is unavailable."));return;}
    EndCompare();if(Services->CancelBinding)Services->CancelBinding();
    BindingCaptureId=Id;BindingListening=true;BindingDeadline=FPlatformTime::Seconds()+20.;BindingReview={};BindingReview.Message=TEXT("Listening for one keyboard or mouse key. No change has been written.");FocusManual();
    UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_LEASE stage=begin slate_active=%d app_focused=%d manual_focused=%d descendant_focused=%d"),
        FSlateApplication::Get().IsActive(),FApp::HasFocus(),HasKeyboardFocus(),HasFocusedDescendants());
}
void SCompassManual::CaptureBindingKey(FKey Key)
{
    if(!BindingCaptureId.IsSet()||!BindingListening||!Services->ReviewBinding)return;
    if(FPlatformTime::Seconds()>=BindingDeadline||!FSlateApplication::Get().IsActive()||!FApp::HasFocus()){
        UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_LEASE stage=interaction_cancel expired=%d slate_active=%d app_focused=%d manual_focused=%d descendant_focused=%d"),
            FPlatformTime::Seconds()>=BindingDeadline,FSlateApplication::Get().IsActive(),FApp::HasFocus(),HasKeyboardFocus(),HasFocusedDescendants());
        CancelBindingCapture(false);SetStatus(TEXT("Binding capture requires the focused game window; live keymap unchanged."));return;}
    if(Key==EKeys::Escape||Key==EKeys::F10||Key==EKeys::Gamepad_FaceButton_Right||Key==EKeys::Gamepad_Special_Right){CancelBindingCapture();return;}
    BindingReview=Services->ReviewBinding(BindingCaptureId.GetValue(),Key);
    if(BindingReview.NoChange){const auto Message=BindingReview.Message;CancelBindingCapture();SetStatus(Message);return;}
    if(BindingReview.Ready){BindingListening=false;BindingDeadline=FPlatformTime::Seconds()+30.;}
}
void SCompassManual::CancelBindingCapture(bool RestoreFocus)
{
    if(Services&&Services->CancelBinding)Services->CancelBinding();
    BindingCaptureId.Reset();BindingListening=false;BindingDeadline=0.;BindingReview={};
    if(RestoreFocus){SetStatus(TEXT("Binding capture canceled; live keymap unchanged."));FocusManual();}
}
void SCompassManual::StageCapturedBinding()
{
    if(!BindingCaptureId.IsSet()||BindingListening||!BindingReview.Ready||!Services->StageBinding)return;
    if(FPlatformTime::Seconds()>=BindingDeadline||!FSlateApplication::Get().IsActive()||!FApp::HasFocus()){
        UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_LEASE stage=interaction_cancel expired=%d slate_active=%d app_focused=%d manual_focused=%d descendant_focused=%d"),
            FPlatformTime::Seconds()>=BindingDeadline,FSlateApplication::Get().IsActive(),FApp::HasFocus(),HasKeyboardFocus(),HasFocusedDescendants());
        CancelBindingCapture(false);SetStatus(TEXT("Binding capture requires the focused game window; live keymap unchanged."));return;}
    const auto Result=Services->StageBinding();CancelBindingCapture(false);
    SetStatus(Result?TEXT("Reviewed key(s) staged. Apply to save through the native owner."):Str(Result.Reason));RefreshVisible(true);FocusManual();
}
FReply SCompassManual::OnPreviewMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    if(BindingCaptureId.IsSet()&&BindingListening){CaptureBindingKey(E.GetEffectingButton());return FReply::Handled();}
    return SCompoundWidget::OnPreviewMouseButtonDown(G,E);
}
void SCompassManual::OnFocusLost(const FFocusEvent& Event)
{EndCompare();if(BindingListening){
    UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_LEASE stage=widget_focus_lost slate_active=%d app_focused=%d cause=%d"),
        FSlateApplication::Get().IsActive(),FApp::HasFocus(),int32(Event.GetCause()));
    CancelBindingCapture(false);SetStatus(TEXT("Binding capture lost keyboard focus; live keymap unchanged."));
}SCompoundWidget::OnFocusLost(Event);}
void SCompassManual::Tick(const FGeometry& G,double Now,float Dt)
{
    SCompoundWidget::Tick(G,Now,Dt);
    if(BindingCaptureId.IsSet()&&(FPlatformTime::Seconds()>BindingDeadline||!FSlateApplication::Get().IsActive()||!FApp::HasFocus()||(!HasKeyboardFocus()&&!HasFocusedDescendants()))){
        const bool Expired=FPlatformTime::Seconds()>BindingDeadline,SlateActive=FSlateApplication::Get().IsActive(),AppFocused=FApp::HasFocus(),ManualFocused=HasKeyboardFocus(),DescendantFocused=HasFocusedDescendants();
        UE_LOG(LogTemp,Display,TEXT("COMPASS_BINDING_LEASE stage=tick_cancel expired=%d slate_active=%d app_focused=%d manual_focused=%d descendant_focused=%d"),
            Expired,SlateActive,AppFocused,ManualFocused,DescendantFocused);
        CancelBindingCapture(false);
        SetStatus(Expired?TEXT("Binding capture timed out; live keymap unchanged."):!SlateActive||!AppFocused?TEXT("Binding capture lost foreground focus; live keymap unchanged."):TEXT("Binding capture lost keyboard focus; live keymap unchanged."));
    }
    if(CompareId.IsSet()&&Services->CompareActive&&!Services->CompareActive()){EndCompare();SetStatus(TEXT("Comparison ended by the native owner; previous view restored."));}const auto Size=G.GetLocalSize();if(Size.X<=0||Size.Y<=0)return;
    // Logical pixels: do not shrink type to squeeze three pages into a
    // narrow viewport. Move contextual notes below the body instead.
    const bool Narrow=Size.X<1100*TextScale||Size.Y<560*TextScale;
    if(!MeasuredLayout||Narrow!=Compact)
    {MeasuredLayout=true;if(Narrow!=Compact){Compact=Narrow;EndCompare();Build();FocusManual();}}
    LastSize=Size;
}
FReply SCompassManual::OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E)
{
    const FKey K=E.GetKey();
    if(BindingCaptureId.IsSet()){
        if(BindingListening){if(!E.IsRepeat())CaptureBindingKey(K);return FReply::Handled();}
        if(K==EKeys::Escape||K==EKeys::F10||K==EKeys::Gamepad_FaceButton_Right||K==EKeys::Gamepad_Special_Right){if(!E.IsRepeat())CancelBindingCapture();return FReply::Handled();}
        if(K==EKeys::Enter&&HasKeyboardFocus()){if(!E.IsRepeat())StageCapturedBinding();return FReply::Handled();}
        return FReply::Unhandled();
    }
    const bool Typing=SearchBox&&(SearchBox->HasKeyboardFocus()||SearchBox->HasFocusedDescendants());const bool EditingText=HasFocusedTextEditor()&&!Typing;
    if(K==EKeys::Escape&&EditingText)return FReply::Unhandled(); // let the focused native editor cancel its own buffer
    if(K==EKeys::Escape||K==EKeys::F10||K==EKeys::Gamepad_FaceButton_Right||K==EKeys::Gamepad_Special_Right)
    {if(!E.IsRepeat()){if(Typing&&!Search.IsEmpty()){SearchBox->SetText(FText::GetEmpty());FocusManual();}else RequestBack();}return FReply::Handled();}
    if(ExitPending)return FReply::Unhandled();
    if(E.IsControlDown()&&K==EKeys::F){FSlateApplication::Get().SetKeyboardFocus(SearchBox.ToSharedRef(),EFocusCause::SetDirectly);return FReply::Handled();}
    if(EditingText)return FReply::Unhandled();
    if(Typing){if(K==EKeys::Enter){if(Services->RememberSearch&&!Search.IsEmpty()&&Category!=TEXT("Developer"))Services->RememberSearch(Search);FocusManual();return FReply::Handled();}return FReply::Unhandled();}
    // Shoulder navigation is explicit regardless of the active row.
    if(K==EKeys::PageUp||K==EKeys::Gamepad_LeftShoulder||K==EKeys::PageDown||K==EKeys::Gamepad_RightShoulder)
    {if(!E.IsRepeat())MoveCategory(K==EKeys::PageUp||K==EKeys::Gamepad_LeftShoulder?-1:1);return FReply::Handled();}
    if(IsInstrumentView()&&HasKeyboardFocus()&&BodyScroll&&(K==EKeys::Gamepad_DPad_Up||K==EKeys::Gamepad_DPad_Down)){
        BodyScroll->SetScrollOffset(FMath::Max(0.f,BodyScroll->GetScrollOffset()+(K==EKeys::Gamepad_DPad_Up?-60.f:60.f)*TextScale));return FReply::Handled();}
    if(IsInstrumentView()||!HasKeyboardFocus())return FReply::Unhandled(); // native Slate navigates focused real controls.
    // Controller D-pad is always logical field navigation. Ordinary keyboard
    // editing and slider input remain with their own focused Slate widget.
    if(K==EKeys::Gamepad_DPad_Up||K==EKeys::Gamepad_DPad_Down){MoveRow(K==EKeys::Gamepad_DPad_Up?-1:1);return FReply::Handled();}
    if(K==EKeys::Gamepad_DPad_Left||K==EKeys::Gamepad_DPad_Right){Adjust(K==EKeys::Gamepad_DPad_Left?-1:1);return FReply::Handled();}
    if(K==EKeys::Gamepad_FaceButton_Bottom&&HasKeyboardFocus()){Adjust(1);return FReply::Handled();}
    return FReply::Unhandled();
}
FReply SCompassManual::OnKeyDown(const FGeometry&,const FKeyEvent& E)
{
    if(BindingCaptureId.IsSet())return FReply::Handled();
    if(ExitPending)return FReply::Unhandled();const auto K=E.GetKey();
    if(HasFocusedTextEditor())return K==EKeys::Escape?FReply::Handled():FReply::Unhandled();
    if(K==EKeys::Tab)return FReply::Unhandled();
    if(E.IsControlDown()&&K==EKeys::Z){Run(Services->Undo,TEXT("Undone."));return FReply::Handled();}
    if(E.IsControlDown()&&K==EKeys::Y){Run(Services->Redo,TEXT("Redone."));return FReply::Handled();}
    if(IsInstrumentView()&&HasKeyboardFocus()&&BodyScroll&&(K==EKeys::Up||K==EKeys::Down)){
        BodyScroll->SetScrollOffset(FMath::Max(0.f,BodyScroll->GetScrollOffset()+(K==EKeys::Up?-60.f:60.f)*TextScale));return FReply::Handled();}
    if(IsInstrumentView()&&(K==EKeys::Up||K==EKeys::Down||K==EKeys::Left||K==EKeys::Right||K==EKeys::Tab||K==EKeys::Enter||K==EKeys::SpaceBar))return FReply::Unhandled();
    if(K==EKeys::Up||K==EKeys::Down){MoveRow(K==EKeys::Up?-1:1);return FReply::Handled();}
    if(K==EKeys::Left||K==EKeys::Right){Adjust(K==EKeys::Left?-1:1,E.IsShiftDown());return FReply::Handled();}
    if(K==EKeys::Enter||K==EKeys::SpaceBar){Adjust(1);return FReply::Handled();}
    if(K==EKeys::C&&!E.IsRepeat()){CompareKey=true;BeginCompare();return FReply::Handled();}
    return FReply::Handled(); // do not leak an unbound field-manual key to gameplay
}
FReply SCompassManual::OnKeyUp(const FGeometry&,const FKeyEvent& E)
{if(E.GetKey()==EKeys::C){EndCompare();CompareKey=false;}return FReply::Handled();}
FReply SCompassManual::OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& E)
{
    if(BindingCaptureId.IsSet())return FReply::Handled();
    if(ExitPending)return FReply::Handled();if(IsInstrumentView()||!HasKeyboardFocus())return FReply::Unhandled();const float V=E.GetAnalogValue();const auto K=E.GetKey();
    if(K==EKeys::Gamepad_LeftY){if(FMath::Abs(V)<.30f)AnalogY=false;if(!AnalogY&&FMath::Abs(V)>.67f){MoveRow(V>0?-1:1);AnalogY=true;}}
    if(K==EKeys::Gamepad_LeftX||K==EKeys::Gamepad_RightX){if(FMath::Abs(V)<.30f)AnalogX=false;if(!AnalogX&&FMath::Abs(V)>.67f){Adjust(V>0?1:-1);AnalogX=true;}}
    return FReply::Handled();
}
