#include "CompassManualPages.h"
#include "CompassEditableInk.h"
#include "WayfinderManuscriptFont.h"
#include "CompassMotorSpecimen.h"
#include "../Compass/Laboratory.h"
#include "../Compass/Advisor.h"
#include "../Compass/PersonalExchange.h"
#include "../CompassNative/AdvisorAccess.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"

namespace CompassManualPages {
namespace {
const FSlateBrush* White(){return FCoreStyle::Get().GetBrush("WhiteBrush");}
using EFace=Wayfinder::ManuscriptFont::EFace;
FSlateFontInfo Type(int32 P,bool B,float S,bool Contrast=false,EFace Role=EFace::Utility){
    return Wayfinder::ManuscriptFont::Make(Role,Compass::Folio::ScaledPoints(P,S),B?TEXT("Bold"):TEXT("Regular"),0,Contrast);
}
FString Wide(const std::string& V){return UTF8_TO_TCHAR(V.c_str());}
struct FPalette {
    FLinearColor Ink,Muted,Paper,Pine;float Scale=1.f;
    // The manual supplies exact white ink only in its owner-backed high contrast mode.
    bool Contrast()const{return Ink==FLinearColor::White;}
    TSharedRef<SWidget> Line(FString T,int32 Size=12,bool Bold=false)const{return SNew(STextBlock).Text(FText::FromString(MoveTemp(T))).AutoWrapText(true).ColorAndOpacity(Bold?Ink:Muted).Font(Type(Size,Bold,Scale,Contrast(),Compass::Folio::ReadingRole(Size,true)));}
    TSharedRef<SWidget> Button(FString T,TFunction<void()> C)const{const auto Name=T;return SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder")).ContentPadding(0).IsFocusable(true).ToolTipText(FText::FromString(Name))
        .AccessibleParams(FAccessibleWidgetData(EAccessibleBehavior::Custom,EAccessibleBehavior::Auto,false)).AccessibleText(FText::FromString(Name)).OnClicked_Lambda([C=MoveTemp(C)]{C();return FReply::Handled();})
        [SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Paper).Padding(FMargin(8,6))[Line(MoveTemp(T),12,true)]];}
};
// True analytic curve plotted only from the current theoretical inputs. No
// world or actor is created; this is explicitly a calculation, not footage.
class SStudyPlot final:public SLeafWidget
{
    TFunction<TArray<FVector2f>()> Samples;FLinearColor Ink,Muted;
public:
    SLATE_BEGIN_ARGS(SStudyPlot){}SLATE_END_ARGS()
    void Construct(const FArguments&,TFunction<TArray<FVector2f>()> Data,FLinearColor I,FLinearColor M){Samples=MoveTemp(Data);Ink=I;Muted=M;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float)const override{return FVector2D(300,138);}
    int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle&,bool)const override
    {
        const auto V=FVector2f(G.GetLocalSize());const auto PG=G.ToPaintGeometry();const FVector2f Origin(20,V.Y-18),Span(FMath::Max(1.f,V.X-36),FMath::Max(1.f,V.Y-38));
        auto Stroke=[&](TArray<FVector2f> Points,FLinearColor C,float W=1.f){FSlateDrawElement::MakeLines(E,Layer,PG,MoveTemp(Points),ESlateDrawEffect::None,C,true,W);};
        Stroke({{20,14},Origin,{V.X-12,Origin.Y}},Ink,1.3f);
        for(int32 I=1;I<=4;++I){const float Y=Origin.Y-Span.Y*I/4.f;Stroke({{20,Y},{V.X-12,Y}},Muted.CopyWithNewOpacity(.24f));}
        auto Data=Samples();if(Data.Num()>1){for(auto& P:Data)P=Origin+FVector2f(Span.X*P.X,-Span.Y*P.Y);Stroke(MoveTemp(Data),Ink,2.f);}
        return Layer;
    }
};
class SCompassLaboratory final:public SCompoundWidget
{
    struct Parameter{FString Label;double Value,Minimum,Maximum,Step;FString Unit;};
    TArray<Parameter> Values;int32 Mode=0;FPalette P;TSharedPtr<SVerticalBox> Body;
    TSharedPtr<SStudyPlot> Plot;
public:
    SLATE_BEGIN_ARGS(SCompassLaboratory){}SLATE_END_ARGS()
    void Construct(const FArguments&,FPalette In){P=In;Select(0);}
    void Select(int32 M)
    {
        Mode=M;
        switch(M){case 0:Values={{TEXT("Gravity"),9.80665,1.6,20,.1,TEXT("m/s²")},{TEXT("Launch speed"),5,0,12,.1,TEXT("m/s")},{TEXT("Mass"),75,20,150,1,TEXT("kg")}};break;
        case 1:Values={{TEXT("Mass"),85,20,200,1,TEXT("kg")},{TEXT("Gravity"),9.80665,1.6,20,.1,TEXT("m/s²")},{TEXT("Air density"),1.225,.3,2,.025,TEXT("kg/m³")},{TEXT("Wing area"),14,4,35,.5,TEXT("m²")},{TEXT("Airspeed"),13,0,40,.5,TEXT("m/s")},{TEXT("Lift coefficient"),.9,0,1.6,.05,TEXT("CL")}};break;
        case 4:Values.Reset();break;
        case 2:Values={{TEXT("Voltage"),24,0,120,1,TEXT("V")},{TEXT("Current"),10,0,40,.5,TEXT("A")},{TEXT("Shaft torque"),2,0,10,.1,TEXT("N·m")},{TEXT("Shaft speed"),900,0,3000,25,TEXT("rpm")}};break;
        default:Values={{TEXT("Fluid density"),1000,600,1600,10,TEXT("kg/m³")},{TEXT("Gravity"),9.80665,1.6,20,.1,TEXT("m/s²")},{TEXT("Head"),5,0,20,.1,TEXT("m")},{TEXT("Flow"),.1,0,1,.01,TEXT("m³/s")},{TEXT("Duration"),30,1,120,1,TEXT("s")}};break;}
        Build();
    }
    FText Result()const
    {
        using namespace Compass::Laboratory;
        if(Mode==0){const auto R=Jump(Values[1].Value,Values[0].Value,Values[2].Value,0);if(R)return FText::FromString(FString::Printf(TEXT("Height %.2f m • airtime %.2f s • weight %.1f N\nNo drag or terrain; launch and landing at equal elevation."),R->HeightM,R->AirTimeS,R->WeightN));}
        if(Mode==1){const auto R=Wing(Values[0].Value,Values[1].Value,Values[2].Value,Values[3].Value,1.65,Values[4].Value,Values[5].Value);if(R)return FText::FromString(FString::Printf(TEXT("Estimated stall %.2f m/s • lift %.1f N\nFixed steady coefficient; not the running Kestrel flight solver."),R->StallMs,R->LiftN));}
        if(Mode==2){const auto R=Motor(Values[0].Value,Values[1].Value,Values[2].Value,Values[3].Value);if(R)return FText::FromString(FString::Printf(TEXT("Input %.1f W • shaft %.1f W • remaining %.1f W"),R->InputW,R->ShaftW,R->UnaccountedW));}
        if(Mode==3){const auto R=Hydraulic(Values[0].Value,Values[1].Value,Values[2].Value,Values[3].Value,Values[4].Value,0);if(R)return FText::FromString(FString::Printf(TEXT("Available %.1f W • displaced %.3f m³\nUpper bound; no losses or resource debit."),R->AvailableW,R->DisplacedM3));}
        return FText::FromString(TEXT("These inputs cannot form a valid physical comparison. No world values changed."));
    }
    TArray<FVector2f> Data()const
    {
        TArray<FVector2f> Out;Out.Reserve(33);
        for(int32 I=0;I<=32;++I){const double X=I/32.;double Y=0.;
            if(Mode==0){const double V=Values[1].Value,G=Values[0].Value,T=(2*V/G)*X;Y=FMath::Clamp((V*T-.5*G*T*T)/45.,0.,1.);}
            else if(Mode==1){const double Speed=X*40;const auto R=Compass::Laboratory::Wing(Values[0].Value,Values[1].Value,Values[2].Value,Values[3].Value,1.65,Speed,Values[5].Value);Y=R?FMath::Clamp(R->LiftN/14000.,0.,1.):0.;}
            else if(Mode==2){const auto R=Compass::Laboratory::Motor(Values[0].Value,Values[1].Value,Values[2].Value,X*3000);if(!R)break;Y=FMath::Clamp(R->ShaftW/3200.,0.,1.);}
            else{const auto R=Compass::Laboratory::Hydraulic(Values[0].Value,Values[1].Value,X*20,Values[3].Value,Values[4].Value,0);Y=R?FMath::Clamp(R->AvailableW/640000.,0.,1.):0.;}
            Out.Add({float(X),float(Y)});
        }return Out;
    }
    void Build()
    {
        SAssignNew(Body,SVerticalBox);auto Tabs=SNew(SHorizontalBox);
        const TCHAR* Names[]={TEXT("Gravity"),TEXT("Wing"),TEXT("Motor"),TEXT("Water"),TEXT("Workshop specimen")};for(int32 I=0;I<5;++I)Tabs->AddSlot().Padding(1)[P.Button(Names[I],[this,I]{Select(I);})];
        Body->AddSlot().AutoHeight()[Tabs];
        if(Mode==4){Plot.Reset();Body->AddSlot().AutoHeight()[MotorSpecimen(P.Ink,P.Muted,P.Paper,P.Scale)];ChildSlot[Body.ToSharedRef()];return;}
        Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("THEORETICAL STUDY  /  no changes to your world"),11,true)];
        Body->AddSlot().AutoHeight().Padding(0,4)[P.Line(Mode==0?TEXT("h = v₀² / 2g    t = 2v₀ / g"):Mode==1?TEXT("L = ½ρv²SCₗ    vₛ = √(2mg / ρSCₗmax)"):Mode==2?TEXT("Pᵢₙ = VI    Pshaft = τω"):TEXT("Pwater = ρgQh"),15,true)];
        for(int32 I=0;I<Values.Num();++I)
        {
            Body->AddSlot().AutoHeight().Padding(0,6,0,1)[SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1)[P.Line(Values[I].Label,12,true)]
              +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).ColorAndOpacity(P.Ink).Font(Type(12,true,P.Scale)).Text_Lambda([this,I]{return FText::FromString(FString::Printf(TEXT("%.2f %s"),Values[I].Value,*Values[I].Unit));})]];
            Body->AddSlot().AutoHeight()[SNew(SSlider).SliderBarColor(P.Muted).SliderHandleColor(P.Pine).Value_Lambda([this,I]{const auto& V=Values[I];return float((V.Value-V.Minimum)/(V.Maximum-V.Minimum));})
                .OnValueChanged_Lambda([this,I](float X){auto& V=Values[I];V.Value=FMath::Clamp(V.Minimum+std::round(X*(V.Maximum-V.Minimum)/V.Step)*V.Step,V.Minimum,V.Maximum);if(Plot)Plot->Invalidate(EInvalidateWidgetReason::Paint);})];
        }
        Body->AddSlot().AutoHeight().Padding(0,12,0,3)[SAssignNew(Plot,SStudyPlot,[this]{return Data();},P.Pine,P.Muted)];
        Body->AddSlot().AutoHeight()[P.Line(Mode==0?TEXT("Horizontal: fraction of airtime • vertical: 0–45 m"):Mode==1?TEXT("Horizontal: 0–40 m/s • vertical: 0–14 kN"):Mode==2?TEXT("Horizontal: 0–3,000 rpm • vertical: 0–3.2 kW"):TEXT("Horizontal: 0–20 m head • vertical: 0–640 kW"),10)];
        Body->AddSlot().AutoHeight().Padding(0,10)[SNew(STextBlock).AutoWrapText(true).Font(Type(13,true,P.Scale)).ColorAndOpacity(P.Ink).Text_Lambda([this]{return Result();})];
        Body->AddSlot().AutoHeight().Padding(0,4)[P.Button(TEXT("Restore study references"),[this]{Select(Mode);})];
        ChildSlot[Body.ToSharedRef()];
    }
};
class SCompassPresets final:public SCompoundWidget
{
    FPalette P;TSharedPtr<FCompassManualServices> Services;TSharedPtr<SVerticalBox> Body;
    enum class EMode:uint8 { Library,Create,Transfer };
    EMode Mode=EMode::Library;
    FString Current,CurrentSource,Feedback,Name,Manifest,ExportText;
    bool Keep=true,Draft=false,RetireConfirm=false;
    TSet<FString> Selected;FCompassPresetTransfer ImportReview;
public:
    SLATE_BEGIN_ARGS(SCompassPresets){}SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FCompassManualServices> S,FPalette In)
    {
        Services=S;P=In;const auto Labels=Services->PresetLabels?Services->PresetLabels():TArray<FCompassPresetChoice>{};
        if(Labels.Num())Current=Labels[0].Key;SelectAll();
    }
    void SetMode(EMode Next){Mode=Next;Feedback.Reset();RetireConfirm=false;Selected.Reset();
        if(Mode==EMode::Create){const auto F=Services->CaptureSources?Services->CaptureSources():TArray<FCompassPresetChoice>{};if(F.Num())CurrentSource=F[0].Key;}
        SelectAll();
    }
    void SelectAll(){
        Selected.Reset();RetireConfirm=false;ExportText.Reset();
        if(Mode==EMode::Library&&Services->PreviewPreset)for(const auto& R:Services->PreviewPreset(Current,Keep))if(R.Eligible)Selected.Add(R.Id);
        if(Mode==EMode::Create&&Services->CaptureFields)for(const auto& R:Services->CaptureFields(CurrentSource,Draft))if(R.Eligible)Selected.Add(R.Id);
        Refresh();
    }
    TSharedRef<SWidget> NameField(FString Hint)
    {return SNew(SEditableTextBox).Style(&CompassEditableInk::Style(P.Contrast())).HintText(FText::FromString(MoveTemp(Hint))).Text(FText::FromString(Name)).OnTextChanged_Lambda([this](const FText& T){Name=T.ToString().Left(128);}).Font(Type(13,false,P.Scale));}
    void FieldRow(const FCompassPresetRow& R,bool Capture)
    {
        const bool Picked=Selected.Contains(R.Id);
        auto Row=SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1)[P.Line(R.Label,12,true)]
            +SHorizontalBox::Slot().AutoWidth().Padding(5,0)[P.Line(Capture?R.After:R.Before+TEXT("  >  ")+R.After,12,true)];
        Body->AddSlot().AutoHeight().Padding(0,5)[Row];
        if(R.Eligible&&Capture&&!R.Reason.IsEmpty())Body->AddSlot().AutoHeight()[P.Line(R.Reason,11)];
        if(R.Eligible)Body->AddSlot().AutoHeight()[P.Button(Picked?TEXT("INCLUDED / exclude"):TEXT("EXCLUDED / include"),[this,Id=R.Id]{if(Selected.Contains(Id))Selected.Remove(Id);else Selected.Add(Id);Refresh();})];
        else Body->AddSlot().AutoHeight()[P.Line(R.Reason.IsEmpty()?TEXT("No change"):R.Reason,11)];
    }
    void FeedbackFor(const Compass::Result& R,FString Success){Feedback=R?MoveTemp(Success):Wide(R.Reason);Refresh();}
    void Refresh()
    {
        SAssignNew(Body,SVerticalBox);
        Body->AddSlot().AutoHeight().Padding(0,5)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Library"),[this]{SetMode(EMode::Library);})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("New module"),[this]{Name.Reset();SetMode(EMode::Create);})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Transfer"),[this]{SetMode(EMode::Transfer);})]];
        if(Services->PresetNotice){const FString Note=Services->PresetNotice();if(!Note.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,6)[P.Line(Note,12,true)];}
        if(Mode==EMode::Library)LibraryPage();else if(Mode==EMode::Create)CreatePage();else TransferPage();
        if(!Feedback.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(Feedback,13,true)];
        ChildSlot[Body.ToSharedRef()];
    }
    void LibraryPage()
    {
        Body->AddSlot().AutoHeight()[P.Line(TEXT("CURATED DEFAULTS AND YOUR IMMUTABLE MODULES"),11,true)];
        const auto Labels=Services->PresetLabels?Services->PresetLabels():TArray<FCompassPresetChoice>{};
        const FCompassPresetChoice* Active=nullptr;
        for(const auto& L:Labels){if(L.Key==Current)Active=&L;
            Body->AddSlot().AutoHeight().Padding(0,2)[P.Button((L.Key==Current?TEXT("> "):TEXT("  "))+L.Label+TEXT(" / ")+L.Detail,[this,L]{Current=L.Key;Name.Reset();Feedback.Reset();SelectAll();})];}
        if(!Active)return;
        Body->AddSlot().AutoHeight().Padding(0,10)[P.Line(Active->Label,17,true)];
        Body->AddSlot().AutoHeight()[P.Button(Keep?TEXT("Keep explicit overrides: ON"):TEXT("Keep explicit overrides: OFF"),[this]{Keep=!Keep;SelectAll();})];
        for(const auto& R:Services->PreviewPreset(Current,Keep))FieldRow(R,false);
        Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(FString::Printf(TEXT("Stage %d selected values"),Selected.Num()),[this]{if(!Services->StagePreset)return;const auto R=Services->StagePreset(Current,Keep,Selected.Array());FeedbackFor(R,TEXT("Selected values are in your draft. Review then Apply."));})];
        if(!Active->Custom)return;
        Body->AddSlot().AutoHeight().Padding(0,9)[P.Line(TEXT("MANAGE LOCAL REVISIONS"),11,true)];
        Body->AddSlot().AutoHeight()[NameField(TEXT("New module name"))];
        Body->AddSlot().AutoHeight().Padding(0,4)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Rename"),[this]{if(Services->RenameDuplicatePreset)FeedbackFor(Services->RenameDuplicatePreset(Current,Name,false),TEXT("New immutable revision saved."));})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Duplicate"),[this]{if(Services->RenameDuplicatePreset)FeedbackFor(Services->RenameDuplicatePreset(Current,Name,true),TEXT("Independent local module saved."));})]];
        Body->AddSlot().AutoHeight().Padding(0,3)[P.Button(RetireConfirm?TEXT("Confirm unlist (history stays)"):TEXT("Unlist from library"),[this]{if(!RetireConfirm){RetireConfirm=true;Refresh();return;}RetireConfirm=false;if(Services->RetirePreset){const auto R=Services->RetirePreset(Current);if(R){Current.Reset();Selected.Reset();}FeedbackFor(R,TEXT("Module unlisted; referenced revisions retained."));}})];
        Body->AddSlot().AutoHeight().Padding(0,6)[P.Button(TEXT("Review portable export"),[this]{if(!Services->ExportPreset)return;ExportText=Services->ExportPreset(Current);Feedback=ExportText.IsEmpty()?TEXT("This module includes private or device-only values and cannot be exported. Create a portable-only module instead."):TEXT("Review and copy the portable manifest below. No transfer is automatic.");Refresh();})];
        if(!ExportText.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,4)[SNew(SBox).HeightOverride(104)[SNew(SMultiLineEditableTextBox).Style(&CompassEditableInk::Style(P.Contrast())).Text(FText::FromString(ExportText)).IsReadOnly(true)]];
    }
    void CreatePage()
    {
        Body->AddSlot().AutoHeight()[P.Line(TEXT("CAPTURE SELECTED REQUESTS / NO SETTINGS CHANGE"),11,true)];
        Body->AddSlot().AutoHeight().Padding(0,5)[NameField(TEXT("Name your module"))];
        const auto Sources=Services->CaptureSources?Services->CaptureSources():TArray<FCompassPresetChoice>{};
        for(const auto& C:Sources)Body->AddSlot().AutoHeight().Padding(0,2)[P.Button((C.Key==CurrentSource?TEXT("> "):TEXT("  "))+C.Label+TEXT(" / ")+C.Detail,[this,C]{CurrentSource=C.Key;SelectAll();})];
        Body->AddSlot().AutoHeight().Padding(0,6)[P.Button(Draft?TEXT("Capture pending draft where present"):TEXT("Capture saved requests"),[this]{Draft=!Draft;SelectAll();})];
        if(Services->CaptureFields)for(const auto& R:Services->CaptureFields(CurrentSource,Draft))FieldRow(R,true);
        Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(FString::Printf(TEXT("Save named module (%d fields)"),Selected.Num()),[this]{
            if(!Services->SavePreset)return;const auto R=Services->SavePreset(CurrentSource,Name,Draft,Selected.Array());if(R){Mode=EMode::Library;Name.Reset();Selected.Reset();}
            FeedbackFor(R,TEXT("Saved and reread exact local preset revision."));})];
    }
    void TransferPage()
    {
        Body->AddSlot().AutoHeight()[P.Line(TEXT("PORTABLE MANIFEST / PASTE, REVIEW, SAVE AS NEW"),11,true)];
        Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("Paste a module you intend to import. Unrecognized or disallowed fields are excluded; privacy-restricted payloads are rejected. Existing settings are never applied automatically."))];
        Body->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(132)[SNew(SMultiLineEditableTextBox).Style(&CompassEditableInk::Style(P.Contrast())).Text(FText::FromString(Manifest)).OnTextChanged_Lambda([this](const FText& T){Manifest=T.ToString().Left(128*1024+1);ImportReview={};})]];
        Body->AddSlot().AutoHeight().Padding(0,5)[P.Button(TEXT("Validate and review manifest"),[this]{if(Services->ReviewImport){ImportReview=Services->ReviewImport(Manifest);Refresh();}})];
        if(!ImportReview.Message.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,5)[SNew(STextBlock).Text_Lambda([this]{return FText::FromString(ImportReview.Message.IsEmpty()?TEXT("Manifest changed; revalidate before saving."):ImportReview.Message);}).AutoWrapText(true).Font(Type(12,true,P.Scale)).ColorAndOpacity(P.Ink)];
        for(const auto& R:ImportReview.Rows)Body->AddSlot().AutoHeight().Padding(0,2)[P.Line(R)];
        if(ImportReview.Ready)Body->AddSlot().AutoHeight().Padding(0,7)[SNew(SButton).IsEnabled_Lambda([this]{return ImportReview.Ready;}).OnClicked_Lambda([this]{
            if(!ImportReview.Ready||!Services->ConfirmImport)return FReply::Handled();const auto R=Services->ConfirmImport(Manifest);if(R){Manifest.Reset();ImportReview={};Mode=EMode::Library;}
            FeedbackFor(R,TEXT("New local module saved. Nothing applied."));return FReply::Handled();})[P.Line(TEXT("Save reviewed copy to local library"),12,true)]];
    }
};
class SCompassProfiles final:public SCompoundWidget
{
    FPalette P;TSharedPtr<FCompassManualServices> Services;TSharedPtr<SVerticalBox> Body;
    FString Current,Comparison,Name,Feedback,Manifest,ExportText;
    enum class EMode { Archive,Capture,Export,Import };
    EMode Mode=EMode::Archive;
    bool Draft=false,ConfirmApply=false;
    TArray<FCompassPresetRow> ReviewedRows;
    FCompassProfileTransfer ImportReview;
    TSet<FString> Selected;
public:
    SLATE_BEGIN_ARGS(SCompassProfiles){}SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FCompassManualServices> S,FPalette In)
    {
        Services=S;P=In;const auto Records=Services->ProfileChoices?Services->ProfileChoices():TArray<FCompassPresetChoice>{};
        if(Records.Num())Current=Records[0].Key;ResetSelection();
    }
    void ResetSelection()
    {
        Selected.Reset();ReviewedRows.Reset();ConfirmApply=false;ExportText.Reset();
        if(Mode==EMode::Capture&&Services->ProfileCaptureFields)ReviewedRows=Services->ProfileCaptureFields(Draft);
        else if(Mode==EMode::Export&&Services->ReviewProfileExport)ReviewedRows=Services->ReviewProfileExport(Current);
        else if(Mode==EMode::Import)ReviewedRows=ImportReview.Fields;
        else if(Services->CompareProfiles)ReviewedRows=Services->CompareProfiles(Current,Comparison);
        for(const auto& R:ReviewedRows)if(R.Eligible)Selected.Add(R.Id);
        Refresh();
    }
    void SetMode(EMode Next)
    {
        Mode=Next;Name.Reset();Feedback.Reset();Manifest.Reset();ExportText.Reset();ImportReview={};Comparison.Reset();ResetSelection();
    }
    TSharedRef<SWidget> NameField(FString Hint)
    {return SNew(SEditableTextBox).Style(&CompassEditableInk::Style(P.Contrast())).HintText(FText::FromString(MoveTemp(Hint))).Text(FText::FromString(Name)).OnTextChanged_Lambda([this](const FText& T){Name=T.ToString().Left(128);}).Font(Type(13,false,P.Scale));}
    void Row(const FCompassPresetRow& R)
    {
        Body->AddSlot().AutoHeight().Padding(0,5)[SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1)[P.Line(R.Label,12,true)]
            +SHorizontalBox::Slot().AutoWidth()[P.Line(Mode==EMode::Archive?R.Before+TEXT("  >  ")+R.After:R.After,12,true)]];
        if(!R.Reason.IsEmpty())Body->AddSlot().AutoHeight()[P.Line(R.Reason,11)];
        if(R.Eligible)Body->AddSlot().AutoHeight()[P.Button(Selected.Contains(R.Id)?TEXT("INCLUDED / exclude"):TEXT("EXCLUDED / include"),[this,Id=R.Id]{ConfirmApply=false;ExportText.Reset();if(Selected.Contains(Id))Selected.Remove(Id);else Selected.Add(Id);Refresh();})];
    }
    void Done(const Compass::Result& R,FString Message){Feedback=R&&R.Reason.empty()?MoveTemp(Message):Wide(R.Reason);Refresh();}
    void Refresh()
    {
        SAssignNew(Body,SVerticalBox);
        Body->AddSlot().AutoHeight().Padding(0,5)[P.Line(TEXT("PERSONAL PROFILE ARCHIVE / LOCAL PLAYER"),13,true)];
        Body->AddSlot().AutoHeight().Padding(0,8)[P.Line(TEXT("Named snapshots retain chosen personal values. Restore them through the actual current Wayfinder owner, or exchange portable selections. This does not switch identity, device calibration or world rules."))];
        Body->AddSlot().AutoHeight()[SNew(SHorizontalBox)+SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Archive"),[this]{SetMode(EMode::Archive);})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Capture snapshot"),[this]{SetMode(EMode::Capture);})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Import copy"),[this]{SetMode(EMode::Import);})]];
        if(Services->ProfileNotice){const auto Notice=Services->ProfileNotice();if(!Notice.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,5)[P.Line(Notice,12,true)];}
        if(Mode==EMode::Capture){
            Body->AddSlot().AutoHeight().Padding(0,5)[NameField(TEXT("Profile archive name"))];
            Body->AddSlot().AutoHeight().Padding(0,5)[P.Button(Draft?TEXT("Pending draft where present"):TEXT("Saved personal requests"),[this]{Draft=!Draft;ResetSelection();})];
            Body->AddSlot().AutoHeight().Padding(0,5)[P.Button(TEXT("Refresh capture review"),[this]{ResetSelection();})];
            for(const auto& R:ReviewedRows)Row(R);
            Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(FString::Printf(TEXT("Save %d chosen fields"),Selected.Num()),[this]{if(!Services->SaveProfileSnapshot)return;const auto R=Services->SaveProfileSnapshot(Name,Draft,Selected.Array());if(R){const auto SavedName=Name.TrimStartAndEnd();Mode=EMode::Archive;Name.Reset();if(Services->ProfileChoices)for(const auto& E:Services->ProfileChoices())if(E.Label==SavedName){Current=E.Key;break;}ResetSelection();}Done(R,TEXT("Personal snapshot saved and reread. Native owner unchanged."));})];
        }else if(Mode==EMode::Export){
            Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("Export reviewed personal fields only"),17,true)];
            Body->AddSlot().AutoHeight()[P.Line(TEXT("The plain data copy excludes original archive name, local player identity, device/display and controller mappings, calibration, world settings, unknowns, consent, locks and history. Nothing is produced until you review the selected values and confirm below."))];
            for(const auto& R:ReviewedRows)Row(R);
            if(Selected.Num())Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(FString::Printf(TEXT("Show %d reviewed fields for copying"),Selected.Num()),[this]{
                if(!Services->ExportProfile)return;FString Text;const auto R=Services->ExportProfile(Current,Selected.Array(),Text);
                ExportText=R?MoveTemp(Text):FString();
                Done(R,TEXT("Portable personal data ready. Copy the text yourself if you wish to share it."));})];
            if(!ExportText.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,5)[SNew(SBox).HeightOverride(132)[SNew(SMultiLineEditableTextBox).Style(&CompassEditableInk::Style(P.Contrast())).Text(FText::FromString(ExportText)).IsReadOnly(true)]];
            Body->AddSlot().AutoHeight().Padding(0,5)[P.Button(TEXT("Back to archive"),[this]{SetMode(EMode::Archive);})];
        }else if(Mode==EMode::Import){
            Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("Import a personal data copy"),17,true)];
            Body->AddSlot().AutoHeight()[P.Line(TEXT("Import creates a new named archive only. Paste the personal manifest into the text box. Existing native settings and older archives are not touched. Unknown entries remain excluded; forbidden scopes, types and invalid units are rejected."))];
            Body->AddSlot().AutoHeight().Padding(0,5)[SNew(SBox).HeightOverride(132)[SNew(SMultiLineEditableTextBox).Style(&CompassEditableInk::Style(P.Contrast())).Text(FText::FromString(Manifest))
                .OnTextChanged_Lambda([this](const FText& T){Manifest=T.ToString().Left(int32(Compass::PersonalExchange::MaxInputBytes)+1);ImportReview={};ReviewedRows.Reset();Selected.Reset();})]];
            Body->AddSlot().AutoHeight()[P.Button(TEXT("Review pasted data"),[this]{if(Services->ReviewProfileImport){ImportReview=Services->ReviewProfileImport(Manifest);ResetSelection();}})];
            if(!ImportReview.Message.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,5)[P.Line(ImportReview.Message,12,true)];
            for(const auto& Notice:ImportReview.Notices)Body->AddSlot().AutoHeight()[P.Line(Notice,11)];
            for(const auto& R:ReviewedRows)Row(R);
            if(ImportReview.Ready){
                Body->AddSlot().AutoHeight().Padding(0,8)[NameField(TEXT("New local archive name"))];
                Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(TEXT("Save reviewed selection as new archive"),[this]{
                    if(!Services->ConfirmProfileImport||!ImportReview.Ready||!Selected.Num())return;
                    const auto R=Services->ConfirmProfileImport(Manifest,Name,Selected.Array());
                    if(R){const auto SavedName=Name.TrimStartAndEnd();if(Services->ProfileChoices)for(const auto& E:Services->ProfileChoices())if(E.Label==SavedName){Current=E.Key;break;}SetMode(EMode::Archive);}Done(R,TEXT("New local archive saved and reread. No native setting was changed."));})];
            }
        }else{
            const auto Records=Services->ProfileChoices?Services->ProfileChoices():TArray<FCompassPresetChoice>{};
            for(const auto& Entry:Records)Body->AddSlot().AutoHeight().Padding(0,3)[P.Button((Current==Entry.Key?TEXT("> "):TEXT("  "))+Entry.Label+TEXT(" / ")+Entry.Detail,[this,Entry]{Current=Entry.Key;Comparison.Reset();Name.Reset();Feedback.Reset();ResetSelection();})];
            const auto* Active=Records.FindByPredicate([this](const FCompassPresetChoice& E){return E.Key==Current;});
            if(Active){
                Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("Compare to"),13,true)];
                Body->AddSlot().AutoHeight()[P.Button(Comparison.IsEmpty()?TEXT("> Current native owner"):TEXT("Current native owner"),[this]{Comparison.Reset();ResetSelection();})];
                for(const auto& Entry:Records)if(Entry.Key!=Current)Body->AddSlot().AutoHeight().Padding(0,2)[P.Button((Comparison==Entry.Key?TEXT("> "):TEXT("  "))+Entry.Label,[this,Entry]{Comparison=Entry.Key;ResetSelection();})];
                Body->AddSlot().AutoHeight().Padding(0,5)[P.Button(TEXT("Refresh comparison"),[this]{ResetSelection();})];
                for(const auto& R:ReviewedRows)Row(R);
                if(Comparison.IsEmpty()&&Selected.Num()){
                    Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(FString::Printf(TEXT("Stage %d selected values"),Selected.Num()),[this]{if(Services->StageProfileFields){ConfirmApply=false;Done(Services->StageProfileFields(Current,Selected.Array()),TEXT("Selected values staged. Review and Apply; actual owner remains unchanged."));}})];
                    if(!ConfirmApply)Body->AddSlot().AutoHeight().Padding(0,5)[P.Button(TEXT("Apply reviewed fields to current player"),[this]{ConfirmApply=true;Refresh();})];
                    else{
                        Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(FString::Printf(TEXT("Confirm restore of %d selected values through the real current player owner? Other profiles, bindings, devices and worlds stay untouched. Failed owner writes use the existing transaction rollback."),Selected.Num()),12,true)];
                        Body->AddSlot().AutoHeight()[SNew(SHorizontalBox)+SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Cancel"),[this]{ConfirmApply=false;Refresh();})]
                            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Confirm apply"),[this]{if(!ConfirmApply||!Services->ApplyProfileFields)return;ConfirmApply=false;
                                const auto R=Services->ApplyProfileFields(Current,Selected.Array());if(R)ResetSelection();Done(R,TEXT("Reviewed values applied to the current native owner."));})]];
                    }
                }
                Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(TEXT("Review portable export"),[this]{SetMode(EMode::Export);})];
                Body->AddSlot().AutoHeight().Padding(0,8)[NameField(TEXT("New archive name"))];
                Body->AddSlot().AutoHeight()[SNew(SHorizontalBox)+SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Rename archive"),[this]{if(Services->RenameDuplicateProfile){const auto R=Services->RenameDuplicateProfile(Current,Name,false);if(R)ResetSelection();Done(R,TEXT("Archive renamed and reread."));}})]
                    +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Duplicate archive"),[this]{if(Services->RenameDuplicateProfile){const auto R=Services->RenameDuplicateProfile(Current,Name,true);if(R)ResetSelection();Done(R,TEXT("Independent archive saved."));}})]];
            }else if(!Records.Num())Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("No named snapshots yet. Capture personal settings to start."))];
        }
        if(!Feedback.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,7)[P.Line(Feedback,13,true)];
        ChildSlot[Body.ToSharedRef()];
    }
};
class SCompassJournal final:public SCompoundWidget
{
    FPalette P;TSharedPtr<FCompassManualServices> Services;TSharedPtr<SVerticalBox> Body;
    FString Current,Feedback;bool Option=false,History=false;
    TArray<FCompassPresetRow> Review;TSet<FString> Selected;
public:
    SLATE_BEGIN_ARGS(SCompassJournal){}SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FCompassManualServices> S,FPalette In){Services=S;P=In;Refresh();}
    void Preview(){Selected.Reset();Review=Services->PreviewRestore?Services->PreviewRestore(Current,Option):TArray<FCompassPresetRow>{};for(const auto& R:Review)if(R.Eligible)Selected.Add(R.Id);Refresh();}
    void Refresh(){
        SAssignNew(Body,SVerticalBox);Body->AddSlot().AutoHeight()[P.Line(TEXT("CHANGE JOURNAL / REVIEW REVERSALS"),12,true)];
        Body->AddSlot().AutoHeight().Padding(0,5)[P.Line(TEXT("Choose a historical transaction or reset category. Existing drafts and protected values are excluded. Staging never bypasses the native Apply or display confirmation."))];
        if(Services->RestoreChoices)for(const auto& C:Services->RestoreChoices())Body->AddSlot().AutoHeight().Padding(0,3)[P.Button((C.Key==Current?TEXT("> "):TEXT("  "))+C.Label+TEXT(" / ")+C.Detail,[this,C]{Current=C.Key;History=C.Custom;Option=History;Feedback.Reset();Preview();})];
        if(!Current.IsEmpty()){
            Body->AddSlot().AutoHeight().Padding(0,6)[P.Button(History?(Option?TEXT("Restore values before revision"):TEXT("Reapply values after revision")):(Option?TEXT("Restore inherited where available"):TEXT("Restore factory defaults")),[this]{Option=!Option;Preview();})];
            if(Review.IsEmpty())Body->AddSlot().AutoHeight()[P.Line(TEXT("No relevant recorded changes."),12)];
            for(const auto& R:Review){
                Body->AddSlot().AutoHeight().Padding(0,4)[P.Line(R.Label+TEXT(" / ")+R.Before+TEXT(" > ")+R.After,12,true)];
                if(R.Eligible)Body->AddSlot().AutoHeight()[P.Button(Selected.Contains(R.Id)?TEXT("INCLUDED"):TEXT("EXCLUDED"),[this,Id=R.Id]{if(Selected.Contains(Id))Selected.Remove(Id);else Selected.Add(Id);Refresh();})];
                else Body->AddSlot().AutoHeight()[P.Line(R.Reason)];
            }
            Body->AddSlot().AutoHeight().Padding(0,7)[P.Button(FString::Printf(TEXT("Stage %d reviewed values"),Selected.Num()),[this]{if(Services->StageRestore){const auto R=Services->StageRestore(Current,Option,Selected.Array());Feedback=R?TEXT("Reviewed restore staged. Review and Apply."):Wide(R.Reason);Preview();}})];
        }
        if(!Feedback.IsEmpty())Body->AddSlot().AutoHeight().Padding(0,5)[P.Line(Feedback,12,true)];
        ChildSlot[Body.ToSharedRef()];
    }
};
class SCompassAdvisor final:public SCompoundWidget
{
    FPalette P;TSharedPtr<FCompassManualServices> Services;
    Compass::Native::FAdvisorCapture Capture;
    Compass::Advisor::FrameGoal Goal;TSharedPtr<SVerticalBox> Results;
    FString Feedback;bool Timer=false,OwnedCapture=false;
public:
    SLATE_BEGIN_ARGS(SCompassAdvisor){}SLATE_END_ARGS()
    void Construct(const FArguments&,TSharedRef<FCompassManualServices> S,FPalette In)
    {
        Services=S;P=In;auto Body=SNew(SVerticalBox);auto Goals=SNew(SHorizontalBox);
        for(const int32 Hz:{60,90,120,165})Goals->AddSlot().Padding(2)[P.Button(FString::Printf(TEXT("%d Hz"),Hz),[this,Hz]{Goal.Hertz=Hz;Refresh();})];
        Body->AddSlot().AutoHeight()[P.Line(TEXT("SETTINGS PAGE TIMINGS / NOT A GAMEPLAY BENCHMARK"),11,true)];
        Body->AddSlot().AutoHeight().Padding(0,8)[Goals];
        Body->AddSlot().AutoHeight().Padding(0,5)[SNew(SHorizontalBox)
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Record"),[this]{if(!Capture.Start(Goal,true)){Feedback=TEXT("Recorder unavailable or already owned by another session.");Refresh();return;}Feedback=TEXT("Recording settings page timing, not world traversal.");Refresh();if(!Timer){Timer=true;RegisterActiveTimer(.5f,FWidgetActiveTimerDelegate::CreateSP(this,&SCompassAdvisor::Update));}})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Stop"),[this]{Capture.Stop();Feedback=TEXT("Stopped this panel's recording.");Refresh();})]
            +SHorizontalBox::Slot().Padding(2)[P.Button(TEXT("Refresh evidence"),[this]{Refresh();})]];
        Body->AddSlot().AutoHeight()[SAssignNew(Results,SVerticalBox)];ChildSlot[Body];Refresh();
    }
    EActiveTimerReturnType Update(double,float){Refresh();if(OwnedCapture)return EActiveTimerReturnType::Continue;Timer=false;return EActiveTimerReturnType::Stop;}
    void Metric(FString Label,const Compass::Advisor::Metric& M,const TCHAR* Unit,double Divisor=1.)
    {
        const FString Value=M.Value?FString::Printf(TEXT("%.2f %s"),*M.Value/Divisor,Unit):M.Status==Compass::Advisor::Quality::Stale?TEXT("stale"):TEXT("not measured");
        Results->AddSlot().AutoHeight().Padding(0,3)[SNew(SHorizontalBox)+SHorizontalBox::Slot().FillWidth(1)[P.Line(MoveTemp(Label),12)]+SHorizontalBox::Slot().AutoWidth()[P.Line(Value,12,true)]];
    }
    void Refresh()
    {
        using namespace Compass::Advisor;
        if(!Results)return;Results->ClearChildren();const auto State=Capture.Read();OwnedCapture=State.Owned;
        Results->AddSlot().AutoHeight().Padding(0,6)[P.Line(FString::Printf(TEXT("Target %.0f Hz  /  p95 %.2f ms"),Goal.Hertz,Budget(Goal).value_or(0.)),15,true)];
        if(!Feedback.IsEmpty())Results->AddSlot().AutoHeight().Padding(0,4)[P.Line(Feedback)];
        if(!State.Available){Results->AddSlot().AutoHeight()[P.Line(TEXT("Native Observatory recording is not available in this build. No performance numbers are inferred."))];return;}
        if(!State.Reading){Results->AddSlot().AutoHeight()[P.Line(TEXT("No recorded timing window. Record explicitly to use the existing Observatory."))];return;}
        Results->AddSlot().AutoHeight().Padding(0,5)[P.Line(State.Historical?TEXT("LAST RECORDED WINDOW / historical"):State.Owned?TEXT("RECORDING / this panel"):TEXT("RECORDING / another owner"),11,true)];
        const auto& S=*State.Reading;
        Results->AddSlot().AutoHeight()[P.Line(FString::Printf(TEXT("%llu frames, %.2f s, %llu rejected"),static_cast<unsigned long long>(S.Samples),S.WindowMs/1000.,static_cast<unsigned long long>(S.Rejected)))];
        Metric(TEXT("Engine frames"),S.EngineHz,TEXT("Hz"));Metric(TEXT("Rendered frames"),S.RenderedHz,TEXT("Hz"));Metric(TEXT("Presented / output"),S.PresentedHz,TEXT("Hz"));Metric(TEXT("Generated"),S.GeneratedHz,TEXT("Hz"));
        Metric(TEXT("Mean frame time"),S.MeanMs,TEXT("ms"));Metric(TEXT("95th percentile"),S.P95Ms,TEXT("ms"));Metric(TEXT("99th percentile"),S.P99Ms,TEXT("ms"));Metric(TEXT("1% low"),S.LowOnePctHz,TEXT("Hz"));
        Metric(TEXT("Game thread"),S.GameMs,TEXT("ms"));Metric(TEXT("Render thread"),S.RenderMs,TEXT("ms"));Metric(TEXT("RHI thread"),S.RhiMs,TEXT("ms"));Metric(TEXT("GPU"),S.GpuMs,TEXT("ms"));
        Metric(TEXT("Local VRAM used"),S.LocalVramUsed,TEXT("MiB"),1048576.);Metric(TEXT("Local VRAM budget"),S.LocalVramBudget,TEXT("MiB"),1048576.);Metric(TEXT("Available system RAM"),S.AvailableRam,TEXT("MiB"),1048576.);
        Context C;if(GEngine&&GEngine->GetGameUserSettings()){const auto Cap=GEngine->GetGameUserSettings()->GetFrameRateLimit();if(Cap>0)C.FrameCapHz=Cap;}
        const auto Assessment=Evaluate(S,Goal,C);Results->AddSlot().AutoHeight().Padding(0,9)[P.Line(Wide(Assessment.Explanation)+TEXT(" This window cannot establish a traversal bottleneck."),13,true)];
        Results->AddSlot().AutoHeight().Padding(0,7)[P.Line(TEXT("For gameplay qualification use the field recorder and matched world routes. Native route-bound recommendations are not yet active."),11)];

    }
};
}
TSharedRef<SWidget> Laboratory(FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale)
{const FPalette Palette{Ink,Muted,Paper,Pine,Scale};return SNew(SCompassLaboratory,Palette);}
TSharedRef<SWidget> Journal(TSharedRef<FCompassManualServices> Services,FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale)
{const FPalette Palette{Ink,Muted,Paper,Pine,Scale};return SNew(SCompassJournal,Services,Palette);}
TSharedRef<SWidget> Profiles(TSharedRef<FCompassManualServices> Services,FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale)
{const FPalette Palette{Ink,Muted,Paper,Pine,Scale};return SNew(SCompassProfiles,Services,Palette);}
TSharedRef<SWidget> Presets(TSharedRef<FCompassManualServices> Services,FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale)
{const FPalette Palette{Ink,Muted,Paper,Pine,Scale};return SNew(SCompassPresets,Services,Palette);}
TSharedRef<SWidget> Advisor(TSharedRef<FCompassManualServices> Services,FLinearColor Ink,FLinearColor Muted,FLinearColor Paper,FLinearColor Pine,float Scale)
{const FPalette Palette{Ink,Muted,Paper,Pine,Scale};return SNew(SCompassAdvisor,Services,Palette);}
}
