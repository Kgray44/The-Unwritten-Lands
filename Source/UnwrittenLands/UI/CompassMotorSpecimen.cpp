#include "CompassMotorSpecimen.h"
#include "WayfinderManuscriptFont.h"
#include "../Compass/MotorFixture.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"

namespace CompassManualPages {
namespace {
using Compass::Laboratory::MotorReading;
using SpecimenKind=Compass::Laboratory::MotorSpecimen;
struct FSpecimenPalette { FLinearColor Ink,Muted,Paper;float Scale; };
using EFace=Wayfinder::ManuscriptFont::EFace;
// Hand-engraved visual readback of the same private workbench. The topology is
// the actual starter crank/generator, contact, motor and flywheel; signed
// values come only from its latest accepted solver step. No wall-time motion.
class SMotorInkPlate final:public SLeafWidget
{
    TFunction<const MotorReading*()> Read;
    TFunction<SpecimenKind()> Mode;
    FLinearColor Ink,Muted,Paper;
    float Scale=1.f;
public:
    SLATE_BEGIN_ARGS(SMotorInkPlate){}SLATE_END_ARGS()
    void Construct(const FArguments&,TFunction<const MotorReading*()> R,TFunction<SpecimenKind()> M,FSpecimenPalette P)
    {Read=MoveTemp(R);Mode=MoveTemp(M);Ink=P.Ink;Muted=P.Muted;Paper=P.Paper;Scale=P.Scale;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(0.,160.*FMath::Clamp(Scale,.85f,1.5f));}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle& Style,bool)const override
    {
        const FVector2f V(G.GetLocalSize());if(V.X<120||V.Y<70)return L;
        const auto Tint=Style.GetColorAndOpacityTint();
        const auto PG=G.ToPaintGeometry();
        const bool Contrast=Ink==FLinearColor::White;
        const auto Accent=Contrast?Ink:FLinearColor(.08f,.29f,.22f,1);
        const auto Loss=Contrast?Ink:FLinearColor(.55f,.25f,.10f,1);
        const auto Sub=Muted.CopyWithNewOpacity(Contrast?.88f:.70f);
        const auto* R=Read?Read():nullptr;
        const auto Kind=Mode?Mode():SpecimenKind::Free;
        auto Pt=[&](float X,float Y){return FVector2f(X*V.X,Y*V.Y);};
        auto Stroke=[&](TArray<FVector2f> Points,FLinearColor C,float W=1.f)
        {for(auto& P:Points)P=Pt(P.X,P.Y);FSlateDrawElement::MakeLines(Out,L+1,PG,MoveTemp(Points),ESlateDrawEffect::None,C*Tint,true,W);};
        auto Circle=[&](float X,float Y,float Radius,FLinearColor C,float W=1.f)
        {
            TArray<FVector2f> Points;Points.Reserve(25);const float RY=Radius*V.X/V.Y;
            for(int32 I=0;I<=24;++I){const float A=2.f*PI*float(I)/24.f;Points.Add({X+Radius*FMath::Cos(A),Y+RY*FMath::Sin(A)});}
            Stroke(MoveTemp(Points),C,W);
        };
        auto Word=[&](const FString& Text,float X,float Y,bool Note=false)
        {
            const int32 Points=Compass::Folio::ScaledPoints(Note?12:10,Scale);
            const auto Font=Wayfinder::ManuscriptFont::Make(Note?EFace::Script:EFace::Utility,Points,TEXT("Regular"),0,Contrast);
            FSlateDrawElement::MakeText(Out,L+2,G.ToPaintGeometry(FVector2f(FMath::Max(1.f,V.X*(1.f-X)),V.Y*.25f),FSlateLayoutTransform(Pt(X,Y))),Text,Font,ESlateDrawEffect::None,Ink*Tint);
        };
        const bool Compact=V.X<390.f;const float Radius=FMath::Min(.034f,22.f/V.X);
        FSlateDrawElement::MakeBox(Out,L,PG,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Paper.CopyWithNewOpacity(.20f)*Tint);
        Stroke({{.015f,.035f},{.985f,.035f},{.985f,.965f},{.015f,.965f},{.015f,.035f}},Sub,.9f);
        // Mechanical branch: crank -> generator. Exact contact position is a
        // solver state (and may be pending); no invented current when open.
        Circle(.09f,.40f,Radius,Ink,1.6f);Stroke({{.09f,.40f},{.048f,.25f},{.025f,.25f}},Ink,1.4f);
        Stroke({{.09f+Radius,.40f},{.245f-Radius,.40f}},Ink,2.f);
        Circle(.245f,.40f,Radius,Ink,1.6f);Stroke({{.245f-Radius*.6f,.40f},{.245f,.29f},{.245f+Radius*.6f,.40f}},Ink,1.f);
        const FLinearColor Wire=R&&R->ContactClosed&&FMath::Abs(R->MotorA)>1.e-5?Accent:Sub;
        Stroke({{.245f,.25f},{.245f,.17f},{.42f,.17f}},Wire,1.5f);
        Circle(.42f,.17f,.005f,Ink);Circle(.50f,.17f,.005f,Ink);
        Stroke({{.42f,.17f},{.50f,R&&R->ContactClosed?.17f:.07f}},R&&R->ContactPending?Loss:Wire,2.f);
        Stroke({{.50f,.17f},{.645f,.17f},{.645f,.25f}},Wire,1.5f);
        Stroke({{.245f,.55f},{.245f,.61f},{.645f,.61f},{.645f,.55f}},Wire,1.5f);
        Circle(.645f,.40f,Radius,Ink,1.7f);Stroke({{.645f-.017f,.43f},{.645f-.017f,.35f},{.645f,.40f},{.645f+.017f,.35f},{.645f+.017f,.43f}},Ink,1.f);
        Stroke({{.645f+Radius,.40f},{.865f-Radius,.40f}},Ink,2.f);
        Circle(.865f,.40f,Radius*1.24f,Ink,1.7f);Circle(.865f,.40f,Radius*.86f,Muted,.85f);
        for(int32 I=0;I<4;++I){const float A=float(I)*PI*.5f;Stroke({{.865f,.40f},{.865f+Radius*.82f*FMath::Cos(A),.40f+Radius*.82f*V.X/V.Y*FMath::Sin(A)}},Muted);}
        // Brake appears only for the real brake specimen; reversed terminal
        // notation follows the actual selected terminal mapping.
        if(R&&Kind==SpecimenKind::Brake)Stroke({{.83f,.56f},{.89f,.56f},{.915f,.48f}},Loss,2.4f);
        if(R&&FMath::Abs(R->ShaftRadS)>1.e-5)
        {
            const float Dir=R->ShaftRadS>0.?1.f:-1.f;
            Stroke({{.865f-.027f*Dir,.15f},{.865f+.030f*Dir,.15f},{.865f+.020f*Dir,.09f}},Accent,1.8f);
            Stroke({{.865f+.030f*Dir,.15f},{.865f+.020f*Dir,.21f}},Accent,1.8f);
        }
        const bool Room=V.X>=650.f*FMath::Max(.9f,Scale);
        Word(Room&&R?FString::Printf(TEXT("Crank %.2f"),R->HandRadS):FString(TEXT("Crank")),.04f,.69f);
        Word(Compact?TEXT("Gen."):TEXT("Generator"),.20f,.69f);
        Word(R?(R->ContactPending?TEXT("Pending"):R->ContactClosed?TEXT("Closed"):TEXT("Open")):TEXT("Contact"),.405f,.29f);
        Word(Room&&R?FString::Printf(TEXT("%.2f V"),R->MotorV):FString(TEXT("Motor")),.615f,.69f);
        Word(Room&&R?FString::Printf(TEXT("%.2f rad/s"),R->ShaftRadS):FString(Compact?TEXT("Wheel"):TEXT("Flywheel")),.79f,.69f);
        if(!Compact)Word(R&&Kind==SpecimenKind::Reversed?TEXT("Reverse poles"):TEXT("Circuit I"),.70f,.035f,true);
        // Energy strip: numerator and partition are the accepted ledger.
        // Winding and brake are already in HeatJ; never stack them twice.
        Stroke({{.055f,.86f},{.945f,.86f}},Sub,4.f);
        if(R&&R->InputJ>1.e-8)
        {
            const float K=float(FMath::Clamp(R->KineticJ/R->InputJ,0.,1.));
            const float H=float(FMath::Clamp(R->HeatJ/R->InputJ,0.,1.-double(K)));
            if(K>0.f)Stroke({{.055f,.86f},{.055f+.89f*K,.86f}},Accent,5.f);
            if(H>0.f)Stroke({{.055f+.89f*K,.86f},{.055f+.89f*(K+H),.86f}},Loss,5.f);
        }
        return L+2;
    }
};
// Actual focusable button stays a normal Slate SButton. Its visible paper
// stroke is independent, responds to hover and focus, and is never a hit target.
class SSpecimenActionInk final:public SLeafWidget
{
    FLinearColor Ink,Paper;TWeakPtr<SButton> Owner;
public:
    SLATE_BEGIN_ARGS(SSpecimenActionInk){}SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor I,FLinearColor P){Ink=I;Paper=P;SetCanTick(false);SetVisibility(EVisibility::HitTestInvisible);}
    void Observe(const TSharedRef<SButton>& B){Owner=B;}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D::ZeroVector;}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 L,const FWidgetStyle& Style,bool)const override
    {
        const FVector2f V(G.GetLocalSize());if(V.X<3||V.Y<3)return L;
        const auto B=Owner.Pin();const bool Focus=B&&B->HasKeyboardFocus(),Hover=B&&B->IsHovered();
        const auto Tint=Style.GetColorAndOpacityTint();const auto PG=G.ToPaintGeometry();
        FSlateDrawElement::MakeBox(Out,L,PG,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Paper.CopyWithNewOpacity(Focus||Hover?.85f:.22f)*Tint);
        auto Stroke=[&](TArray<FVector2f> P,float W){FSlateDrawElement::MakeLines(Out,L+1,PG,MoveTemp(P),ESlateDrawEffect::None,Ink.CopyWithNewOpacity(Focus||Hover?.88f:.28f)*Tint,true,W);};
        Stroke({{4,V.Y-3},{V.X*.48f,V.Y-4},{V.X-4,V.Y-3}},1.25f);
        if(Focus){Stroke({{3,12},{3,3},{12,3}},2.f);Stroke({{V.X-12,V.Y-3},{V.X-3,V.Y-3},{V.X-3,V.Y-12}},2.f);}
        return L+1;
    }
};
class SMotorSpecimen final:public SCompoundWidget {
    Compass::Laboratory::MotorFixture Fixture;
    FLinearColor Ink,Muted,Paper;
    float Scale=1.f;
    FString Feedback;
    TSharedPtr<SMotorInkPlate> Plate;
    TSharedRef<SWidget> Button(const TCHAR* Label,TFunction<void()> Action){
        const FText Name=FText::FromString(Label);
        const auto Brush=SNew(SSpecimenActionInk,Ink,Paper);TSharedPtr<SButton> B;
        SAssignNew(B,SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).IsFocusable(true)
            .ToolTipText(Name).AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::Custom,EAccessibleBehavior::Auto,false)).AccessibleText(Name)
            .OnHovered_Lambda([Brush]{Brush->Invalidate(EInvalidateWidgetReason::Paint);}).OnUnhovered_Lambda([Brush]{Brush->Invalidate(EInvalidateWidgetReason::Paint);})
            .OnClicked_Lambda([this,Action=MoveTemp(Action)]{Action();if(Plate)Plate->Invalidate(EInvalidateWidgetReason::Paint);return FReply::Handled();})
            [SNew(SOverlay)+SOverlay::Slot()[Brush]+SOverlay::Slot().Padding(FMargin(7,5))
                [SNew(STextBlock).Text(Name).AutoWrapText(true).ColorAndOpacity(Ink)
                    .Font(Wayfinder::ManuscriptFont::Make(EFace::Utility,Compass::Folio::ScaledPoints(12,Scale),TEXT("Regular"),0,Ink==FLinearColor::White))]];
        Brush->Observe(B.ToSharedRef());return B.ToSharedRef();
    }
    TSharedRef<SWidget> Line(const TCHAR* Label,bool Bold=false){
        return SNew(STextBlock).Text(FText::FromString(Label)).AutoWrapText(true).ColorAndOpacity(Bold?Ink:Muted)
            .Font(Wayfinder::ManuscriptFont::Make(Bold?Wayfinder::ManuscriptFont::EFace::Book:Wayfinder::ManuscriptFont::EFace::Utility,Compass::Folio::ScaledPoints(Bold?16:12,Scale),Bold?TEXT("Bold"):TEXT("Regular"),0,Ink==FLinearColor::White));
    }
    void Open(Compass::Laboratory::MotorSpecimen Mode){
        Feedback=Fixture.Open(Mode,true)?TEXT("Private specimen prepared through actual workshop placement and circuit validation."):TEXT("Close the current specimen first, or the workshop rejected construction.");
    }
    void Step(unsigned Count){
        const auto Done=Fixture.Advance(Count);
        Feedback=Fixture.Faulted()?TEXT("Specimen stopped: invalid solver readback or energy reconciliation. Reset or close."):
            FString::Printf(TEXT("%u fixed steps accepted. A stopped crank or the 60-second bound permits no idle advancement."),Done);
    }
    FText Reading()const{
        const auto* R=Fixture.Latest();
        if(!R)return FText::FromString(TEXT("No specimen. Open one explicitly to begin."));
        return FText::FromString(FString::Printf(
            TEXT("Tick %llu | %.3f s | Contact %s%s\nCrank %.3f rad/s | motor %.3f rad/s\nMotor %.3f V | %.3f A | %.3f N m\nHand input %.3f J | kinetic %.3f J | heat %.3f J\nWinding loss %.3f J | brake work %.3f J\nEnergy residual %.3g J"),
            static_cast<unsigned long long>(R->Tick),double(R->Tick)*Compass::Laboratory::MotorFixture::StepSeconds,
            R->ContactClosed?TEXT("closed"):TEXT("open"),R->ContactPending?TEXT(" (transition pending)"):TEXT(""),
            R->HandRadS,R->ShaftRadS,R->MotorV,R->MotorA,R->TorqueNm,R->InputJ,R->KineticJ,R->HeatJ,R->WindingJ,R->LoadJ,R->ResidualJ));
    }
public:
    SLATE_BEGIN_ARGS(SMotorSpecimen){}SLATE_END_ARGS()
    void Construct(const FArguments&,FLinearColor InInk,FLinearColor InMuted,FLinearColor InPaper,float InScale){
        Ink=InInk;Muted=InMuted;Paper=InPaper;Scale=InScale;
        using Mode=Compass::Laboratory::MotorSpecimen;
        ChildSlot[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Paper.CopyWithNewOpacity(.30f)).Padding(9)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Line(TEXT("Workshop plate  /  circuit and flywheel"),true)]
        +SVerticalBox::Slot().AutoHeight().Padding(0,6)[Line(TEXT("INGENUITY  /  Private production workbench. Memory only; no world, save, item or reward."))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Open free"),[this]{Open(Mode::Free);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Open brake"),[this]{Open(Mode::Brake);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Open reversed"),[this]{Open(Mode::Reversed);})]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,6)[SAssignNew(Plate,SMotorInkPlate,
            TFunction<const MotorReading*()>([this]{return Fixture.Latest();}),TFunction<Compass::Laboratory::MotorSpecimen()>([this]{return Fixture.CurrentSpecimen();}),(FSpecimenPalette{Ink,Muted,Paper,Scale}))]
        +SVerticalBox::Slot().AutoHeight()[Line(TEXT("Energy strip: stored kinetic (first) / reconciled heat (second). Start crank, step, then close contact to load. Shaft and crank readings in rad/s."))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Toggle crank"),[this]{Feedback=Fixture.ToggleCrank()?TEXT("Crank command admitted."):TEXT("Crank command refused.");})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Toggle contact"),[this]{Feedback=Fixture.ToggleContact()?TEXT("Contact command admitted."):TEXT("Contact command refused.");})]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Step 1/120 s"),[this]{Step(1);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Step 0.1 s"),[this]{Step(12);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Step 1 s"),[this]{Step(120);})]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Ink)
            .Font(Wayfinder::ManuscriptFont::Make(EFace::Utility,Compass::Folio::ScaledPoints(12,Scale),TEXT("Regular"),0,Ink==FLinearColor::White)).Text_Lambda([this]{return Reading();})]
        +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Muted).Text_Lambda([this]{return FText::FromString(Feedback);})]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Discard & reset specimen"),[this]{Feedback=Fixture.Reset(true)?TEXT("Private specimen reset."):TEXT("Reset refused.");})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Discard & close specimen"),[this]{Feedback=Fixture.Close(true)?TEXT("Private specimen discarded."):TEXT("No specimen open.");})]]]];
    }
};
}
TSharedRef<SWidget> MotorSpecimen(FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,float Scale){
    return SNew(SMotorSpecimen,Ink,Muted,Paper,Scale);
}
}
