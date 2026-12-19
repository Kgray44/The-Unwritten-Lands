#pragma once

#include "FieldInk.h"
#include "FittingMarks.h"
#include "FittingFocus.h"
#include "../../Identity/CreatorFitting.h"
#include "../../Identity/CreatorThumbnails.h"
#include "Engine/Texture2D.h"
#include "Widgets/Images/SImage.h"
#include "../../Identity/IdentityFitting.h"
#include "../../Camera/FreeGazeCamera.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "ForestEdge.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace WayfinderII
{
class SFitting final : public SCompoundWidget
{
    using Result=Identity::ECreatorResult;
    using Frame=Identity::Creator::EFrame;
    enum class EPanel { Appearance, Clothing, Outfits };
    static constexpr int Presets=Identity::Count;
    static constexpr int Sets=Presets+1;
    Identity::FCreatorFitting Fitting;
    Identity::FCreatorState Data;
    TSharedPtr<Identity::FCreatorThumbnails> Portraits;
    bool NewCards=false;
    TSharedPtr<SWidget> Card(UTexture2D* Texture)
    {
        if (!Texture) return {};
        // The image owns the brush and the cache that pins its texture.
        // Button replacement or closing the menu may outlive this widget.
        auto Brush=MakeShared<FSlateBrush>();
        Brush->DrawAs=ESlateBrushDrawType::Image;
        Brush->SetResourceObject(Texture);
        Brush->SetImageSize(FVector2f(256,256));
        return SNew(SBox).HeightOverride(56.f*Ink->Scale).HAlign(HAlign_Center)
        [
            SNew(SBox).WidthOverride(56.f*Ink->Scale)
            [
                SNew(SImage).Image_Lambda([Brush,Keep=Portraits]() -> const FSlateBrush* {
                    return Keep.IsValid() ? &Brush.Get() : nullptr;
                })
            ]
        ];
    }
    TSharedPtr<FIdentityInspection> View;
    TWeakObjectPtr<UFreeGazeCamera> Camera;
    TSharedPtr<FWayfinderSession> Player;
    TOptional<FFieldInk> Ink;
    TFunction<void()> Return;
    EPanel Panel=EPanel::Clothing;
    int Slot=Identity::Coat;
    int Outfit=INDEX_NONE;
    bool Naming=false,Renaming=false,Closed=false,ConfirmExit=false;
    bool FillLight=true;
    double AxisTime[2]{};
    FString Feedback;
    TSharedPtr<SEditableTextBox> NameField;
    TSharedPtr<STextBlock> Status;
    struct FChoice
    {
        FitKey Key;
        TSharedPtr<SButton> Widget;
    };
    TArray<FChoice> Buttons;
    FitFocus Focus{{FitControl::Category,Identity::Coat}};
    uint64 LayoutVersion=0;
    FitKey NameReturn{FitControl::Save};
    void Release()
    {
        if (Closed) return;
        Closed=true;
        if (Camera.IsValid() && View && Camera->InspectModal.IsBoundToObject(View.Get()))
            Camera->InspectModal.Unbind();
        if (View) View->ReleaseInspection();
        Fitting.Discard();
        View.Reset();
    }
    void Leave(bool Applied)
    {
        auto Keep=SharedThis(this);
        Release();
        if (!Player->HUD.IsValid()) return;
        if (Applied) Player->HUD->CloseFieldMenu();
        else { Player->HUD->SetActionBook(false); Return(); }
    }
    void BackOrDiscard()
    {
        if (Naming) { CancelName(); return; }
        if (!Data.bDirty) { Leave(false); return; }
        if (ConfirmExit) { ConfirmExit=false; Focus.Wanted=ExitReturn; }
        else { ExitReturn=Focus.Wanted; ConfirmExit=true; Focus.Wanted={FitControl::CancelName}; }
        Build();
    }
    FitKey ExitReturn{FitControl::Tab};
    void Message()
    {
        if (!Status || !View) return;
        Status->SetText(FText::FromString(View->Blocked ? FString(TEXT("View blocked. Turn or move to open ground.")) :
            !Feedback.IsEmpty() ? Feedback : Data.bDirty ? FString(TEXT("Preview   ·   Unsaved changes")) :
            Data.Status==Identity::FGuestFit::EState::SavedOnly ? FString(TEXT("Saved locally   ·   Apply to retry")) :
            FString(TEXT("Current look"))));
    }
    void Refresh(Result R)
    {
        if (Closed) return;
        if (R==Result::Stored) { Leave(true); return; }
        if (Fitting.Read(Data)!=Result::Ok) { Leave(false); return; }
        Feedback.Reset();
        if (R==Result::InvalidName) Feedback=TEXT("Use a unique name, 1–20 letters, digits or spaces.");
        else if (R==Result::MissingPack) Feedback=TEXT("The trail pack is unavailable.");
        else if (R==Result::StoreFailed) Feedback=TEXT("Could not save. Your draft is still here.");
        else if (R!=Result::Ok) Feedback=TEXT("That choice is unavailable.");
        View->FrameBrim=Data.Draft.Id[Identity::Hat]!=0;
        if (!Data.Outfits.IsValidIndex(Outfit)) Outfit=INDEX_NONE;
        Build();
    }
    void PointAt(int Id)
    {
        Slot=Id;
        using namespace Identity;
        Creator::SelectFrame(*View,Panel==EPanel::Appearance || Slot==Hat ? Frame::Face :
            Slot==Footwear ? Frame::Boots : Slot==TrailPack ? Frame::Shoulders : Frame::FullLength);
        // Keep a chosen inspection angle across facial features.
        if (Panel!=EPanel::Appearance || Slot==Presets)
        {
            View->ResetInspection();
            Creator::SelectBearing(*View,Slot==TrailPack ? 12 : 0);
        }
        if (Slot==Sets) Focus.Wanted={FitControl::Outfit,Outfit};
        else if (Slot==Presets) Focus.Wanted={FitControl::Preset};
        else Focus.Wanted={FitControl::Variant,Data.Draft.Id[Slot],Slot};
        Build();
    }
    void Switch(EPanel Target)
    {
        Panel=Target;
        PointAt(Panel==EPanel::Appearance ? Presets : Panel==EPanel::Clothing ? int(Identity::Coat) : Sets);
    }
    TSharedRef<SWidget> Text(FString Label,FLinearColor Color,int Size=13)
    {
        return SNew(STextBlock).Text(FText::FromString(Label)).ColorAndOpacity(Color)
            .Font(FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Size*Ink->Scale))).Justification(ETextJustify::Center);
    }
    TSharedRef<SWidget> Button(FitKey Key,FString Label,TFunction<void()> Act,bool Chosen=false,
        TArray<FLinearColor> Samples={},bool Enabled=true,
        TSharedPtr<SWidget> Illustration={})
    {
        Focus.Offer(Buttons.Num(),Key,Chosen,Enabled);
        const bool Primary=Key.Control==FitControl::Apply || Key.Control==FitControl::SaveName;
        const bool Tab=Key.Control==FitControl::Tab;
        const bool Tile=Key.Control==FitControl::Variant || Key.Control==FitControl::Outfit || Key.Control==FitControl::Preset;
        const bool Marked=Chosen && Tile;
        const FLinearColor Fill=Primary ? Ink->Brass : Marked ? Ink->Pine :
            Tile ? Ink->Sea.CopyWithNewOpacity(1.f) : Ink->Deep;
        const auto Foreground=Primary ? Ink->Deep : Chosen ? Ink->Brass : Ink->Ivory;
        auto Face=SNew(SVerticalBox);
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        if (Illustration) Face->AddSlot().AutoHeight()[ Illustration.ToSharedRef() ];
        if (!Samples.IsEmpty())
        {
            auto Swatches=SNew(SHorizontalBox);
            for (auto C:Samples)
                Swatches->AddSlot().FillWidth(1)[ SNew(SBox).HeightOverride((Illustration ? 10.f : 46.f)*Ink->Scale)
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(C) ] ];
            Face->AddSlot().AutoHeight().Padding(0,0,0,4)[ Swatches ];
        }
        Face->AddSlot().AutoHeight()
        [ SNew(SBox).HeightOverride((Tab ? 32.f : 28.f)*Ink->Scale)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [ SNew(STextBlock).Text(FText::FromString(Marked ? FString(TEXT("✓  "))+Label : Label))
                    .Font(FCoreStyle::GetDefaultFontStyle(Primary || Chosen || Tab ? "Bold" : "Regular",
                        FMath::RoundToInt((Tab || Primary ? 15 : 14)*Ink->Scale)))
                    .ColorAndOpacity(Foreground) ] ] ];
        if (Tab || Key.Control==FitControl::Category)
            Face->AddSlot().AutoHeight()[ SNew(SBox).HeightOverride(Chosen ? 3.f : 1.f)
                [ SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(
                    Chosen ? Ink->Brass : Ink->Mist.CopyWithNewOpacity(.22f)) ] ];
        auto B=SNew(SButton).IsEnabled(Enabled).ContentPadding(FMargin(Tab ? 5.f : 7.f,Primary ? 8.f : 4.f))
            .ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
            .OnClicked_Lambda([Weak=SharedThis(this).ToWeakPtr(),Key,Version=LayoutVersion,Act=MoveTemp(Act)]{
                const auto Self=Weak.Pin();
                if (!Self || !FitActionCurrent(Self->Closed,Self->LayoutVersion,Version)) return FReply::Handled();
                Self->Focus.Wanted=Key;
                Act();
                return FReply::Handled();
            })[ Face ];
        Buttons.Add(FChoice{Key,B});
        return SNew(SBorder).Padding(2).BorderImage(White)
            .BorderBackgroundColor_Lambda([Weak=B.ToWeakPtr(),Ring=Ink->Ivory,Marked,Gold=Ink->Brass]{
                const auto Item=Weak.Pin();
                if (Item && (Item->HasAnyUserFocus().IsSet() || Item->IsHovered())) return Ring;
                return Marked ? Gold : FLinearColor::Transparent;
            })[ SNew(SBorder).BorderImage(White).Padding(0).BorderBackgroundColor(Fill)[ B ] ];
    }
    TArray<FLinearColor> Palette(const Identity::FLook& Look,bool Body)
    {
        using namespace Identity;
        TArray<FLinearColor> Colors;
        for (auto Key:{Skin,Hair,Eyes,Coat,Mantle,Footwear,Hat})
        {
            if (Body!=(Key==Skin || Key==Hair || Key==Eyes)) continue;
            const auto O=Data.Option(Key,Look.Id[Key]);
            if (O && O->Swatch) Colors.Add(O->Swatch.GetValue());
        }
        return Colors;
    }
    TSharedRef<SWidget> OutfitMarks(const Identity::FLook& Look)
    {
        auto Rail=SNew(SHorizontalBox);
        for (auto Key:{Identity::Coat,Identity::Footwear,Identity::Mantle,Identity::Hat,Identity::TrailPack})
        {
            const auto O=Data.Option(Key,Look.Id[Key]);
            if (O && !O->bRemoves)
                Rail->AddSlot().FillWidth(1)[ SNew(SBox).HeightOverride(28*Ink->Scale)[ SNew(SFittingMark,*O,Ink->Ivory) ] ];
        }
        return Rail;
    }
    void Build();
    void Name(bool Rename)
    {
        NameReturn=Focus.Wanted;
        Renaming=Rename;
        Naming=true;
        Build();
    }
    void CancelName()
    {
        Naming=false;
        Feedback.Reset();
        Focus.Wanted=NameReturn;
        Build();
    }
    void SaveName()
    {
        if (!NameField || Closed) return;
        const auto Input=NameField->GetText().ToString().TrimStartAndEnd();
        const auto R=Renaming ? Fitting.Rename(Outfit,Input) : Fitting.SaveAs(Input);
        Naming=R!=Result::Ok;
        if (!Naming)
        {
            if (!Renaming) Outfit=Data.Outfits.Num();
            Focus.Wanted={FitControl::Outfit,Outfit};
        }
        Refresh(R);
    }
public:
    SLATE_BEGIN_ARGS(SFitting) {}
    SLATE_END_ARGS()
    ~SFitting() override { Release(); }
    static bool Available(AHorizonController* PC)
    {
        auto* Rig=UFreeGazeCamera::Find(PC);
        return Rig && !Rig->InspectModal.IsBound() && Identity::FCreatorFitting::Availability(PC)==Result::Ok;
    }
    void Construct(const FArguments&,TSharedRef<FWayfinderSession> InPlayer,TFunction<void()> Back)
    {
        Player=InPlayer;
        Return=MoveTemp(Back);
        Ink.Emplace(*InPlayer);
        Ink->Scale*=1.14f;
    }
    bool Start()
    {
        Camera=UFreeGazeCamera::Find(Player->PC.Get());
        if (!Camera.IsValid() || Camera->InspectModal.IsBound() || Fitting.Begin(Player->PC.Get())!=Result::Ok ||
            Fitting.Read(Data)!=Result::Ok) return false;
        Portraits=MakeShared<Identity::FCreatorThumbnails>();
        Portraits->Load(FSimpleDelegate::CreateLambda([Weak=SharedThis(this).ToWeakPtr()]{
            if (auto Self=Weak.Pin()) Self->NewCards=true;
        }));
        View=MakeShared<FIdentityInspection>();
        View->Coast=Player->Island();
        View->Subject=Player->PC->GetPawn();
        View->FrameBrim=Data.Draft.Id[Identity::Hat]!=0;
        View->OnObstructed=[Weak=SharedThis(this).ToWeakPtr()](bool){
            if (const auto Self=Weak.Pin()) Self->Message();
        };
        View->SetPresentation(Player->Preferences->Options.ReducedMotion,FillLight);
        Camera->InspectModal.BindSP(View.ToSharedRef(),&FIdentityInspection::Inspect);
        Player->HUD->SetActionBook(true);
        RegisterActiveTimer(.33f,FWidgetActiveTimerDelegate::CreateSP(this,&SFitting::Check));
        Build();
        return true;
    }
    EActiveTimerReturnType Check(double,float)
    {
        if (Closed) return EActiveTimerReturnType::Stop;
        if (!Player->HUD.IsValid() || !Player->HUD->IsFieldMenuOpen()) { Release(); return EActiveTimerReturnType::Stop; }
        if (!Fitting.Current() || !Camera.IsValid() || !Camera->InspectModal.IsBoundToObject(View.Get()) || !Player->PC.IsValid() ||
            Player->PC->GetPawn()!=View->Subject.Get() || Player->Island()!=View->Coast.Get() ||
            Player->PC->FirstPersonWalk() || Player->PC->GetViewTarget()!=View->Subject.Get())
        { Leave(false); return EActiveTimerReturnType::Stop; }
        // React only to newly available choices. Never interrupt naming,
        // an active pointer action or a discard confirmation.
        const auto& App=FSlateApplication::Get();
        if (!Naming && !ConfirmExit && !App.HasAnyMouseCaptor() && App.GetPressedMouseButtons().IsEmpty())
        {
            const auto* Kit=UIdentityFitting::ForMenu(Player->PC.Get());
            if (Kit && (NewCards || Kit->HasPortraitForms()!=Data.bPortraitForms ||
                Kit->HasPackChoice()!=Data.bCanEquipPack))
            {
                if (Fitting.Read(Data)!=Result::Ok) { Leave(false); return EActiveTimerReturnType::Stop; }
                Focus.Remember(Buttons,[](const FChoice& Choice){return Choice.Widget->HasAnyUserFocus().IsSet();});
                Build();
            }
        }
        return EActiveTimerReturnType::Continue;
    }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E) override
    {
        if (Closed) return FReply::Handled();
        const auto K=E.GetKey();
        if (K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right)
        {
            if (!E.IsRepeat()) { BackOrDiscard(); }
        }
        else if (Naming || ConfirmExit) return FReply::Unhandled();
        else if (K==EKeys::PageUp || K==EKeys::Gamepad_LeftShoulder) Switch(EPanel((int(Panel)+2)%3));
        else if (K==EKeys::PageDown || K==EKeys::Gamepad_RightShoulder) Switch(EPanel((int(Panel)+1)%3));
        else if (K==EKeys::Q) Identity::Creator::StepBearing(*View,-1);
        else if (K==EKeys::E) Identity::Creator::StepBearing(*View,1);
        else if (K==EKeys::Z || K==EKeys::Gamepad_FaceButton_Top) Identity::Creator::StepFrame(*View,1);
        else if (K==EKeys::Gamepad_FaceButton_Left && !E.IsRepeat())
        {
            if (Data.UndoStatus==Result::Ok)
            {
                // A shortcut need not be on the last clicked button.
                Focus.Remember(Buttons,[User=E.GetUserIndex()](const FChoice& Choice){
                    return Choice.Widget->HasUserFocus(User).IsSet();
                });
                Refresh(Fitting.Undo());
            }
        }
        else return FReply::Unhandled();
        return FReply::Handled();
    }
    FReply OnAnalogValueChanged(const FGeometry&,const FAnalogInputEvent& Event) override
    {
        const bool Vertical=Event.GetKey()==EKeys::Gamepad_RightY;
        if ((!Vertical && Event.GetKey()!=EKeys::Gamepad_RightX) || Naming || ConfirmExit || Closed || !View) return FReply::Unhandled();
        double& Last=AxisTime[int(Vertical)];
        const double Now=FPlatformTime::Seconds();
        const double Dt=Now-Last>.1 ? 1./60. : FMath::Clamp(Now-Last,0.,.05);
        Last=Now;
        const double Raw=Event.GetAnalogValue();
        const double Rate=FMath::Sign(Raw)*FMath::Clamp((FMath::Abs(Raw)-.18)/.82,0.,1.)*Dt;
        if (Rate!=0.) View->AdjustInspection(Vertical ? 0. : Rate*110.,Vertical ? Rate*.7 : 0.);
        return FReply::Handled();
    }
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton || Naming || ConfirmExit || Closed) return FReply::Handled();
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override { return FReply::Handled().ReleaseMouseCapture(); }
    FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
    {
        if (!HasMouseCapture() || Closed) return FReply::Unhandled();
        if (View && !Naming && !ConfirmExit) View->AdjustInspection(E.GetCursorDelta().X*.25,0.);
        return FReply::Handled();
    }
    FReply OnMouseWheel(const FGeometry&,const FPointerEvent& E) override
    {
        if (View && !Naming && !ConfirmExit) View->AdjustInspection(0.,E.GetWheelDelta()*.12);
        return FReply::Handled();
    }
};
}
