#include "CompassMotorSpecimen.h"
#include "WayfinderManuscriptFont.h"
#include "../Compass/MotorFixture.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"

namespace CompassManualPages {
namespace {
class SMotorSpecimen final:public SCompoundWidget {
    Compass::Laboratory::MotorFixture Fixture;
    FLinearColor Ink,Muted,Paper;
    float Scale=1.f;
    FString Feedback;
    TSharedRef<SWidget> Button(const TCHAR* Label,TFunction<void()> Action){
        return SNew(SButton).ContentPadding(FMargin(5,4)).OnClicked_Lambda([Action=MoveTemp(Action)]{Action();return FReply::Handled();})
            [SNew(STextBlock).Text(FText::FromString(Label)).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),FMath::RoundToInt(12*Scale)))];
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
        ChildSlot[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Paper).Padding(12)
        [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight()[Line(TEXT("INGENUITY / PRIVATE WORKSHOP SPECIMEN"),true)]
        +SVerticalBox::Slot().AutoHeight().Padding(0,6)[Line(TEXT("Actual production solver, not an analytical graph. No live world, save, item or reward is connected. All specimens are memory-only and discarded on exit."))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Open free"),[this]{Open(Mode::Free);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Open brake"),[this]{Open(Mode::Brake);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Open reversed"),[this]{Open(Mode::Reversed);})]]
        +SVerticalBox::Slot().AutoHeight()[Line(TEXT("Start crank, advance with contact open, then close contact and advance. Open it again to inspect the flywheel coasting."))]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Toggle crank"),[this]{Feedback=Fixture.ToggleCrank()?TEXT("Crank command admitted."):TEXT("Crank command refused.");})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Toggle contact"),[this]{Feedback=Fixture.ToggleContact()?TEXT("Contact command admitted."):TEXT("Contact command refused.");})]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Step 1/120 s"),[this]{Step(1);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Step 0.1 s"),[this]{Step(12);})]
            +SHorizontalBox::Slot().FillWidth(1).Padding(2)[Button(TEXT("Step 1 s"),[this]{Step(120);})]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,8)[SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(Ink)
            .Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),FMath::RoundToInt(13*Scale))).Text_Lambda([this]{return Reading();})]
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
