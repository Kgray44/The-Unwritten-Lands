#pragma once

#include "FieldInk.h"
#include "FittingMarks.h"
#include "FittingFocus.h"
#include "../../Identity/CreatorFitting.h"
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
    TSharedPtr<FIdentityInspection> View;
    TWeakObjectPtr<UFreeGazeCamera> Camera;
    TSharedPtr<FWayfinderSession> Player;
    TOptional<FFieldInk> Ink;
    TFunction<void()> Return;
    EPanel Panel=EPanel::Clothing;
    int Slot=Identity::Coat;
    int Outfit=INDEX_NONE;
    bool Naming=false,Renaming=false,Closed=false;
    float Drag=0.f;
    double NextAxis=0.;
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
        Creator::SelectBearing(*View,Slot==TrailPack ? 12 : 0);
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
        auto Face=SNew(SVerticalBox);
        const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
        if (Illustration) Face->AddSlot().AutoHeight()[ Illustration.ToSharedRef() ];
        if (!Samples.IsEmpty())
        {
            auto Swatches=SNew(SHorizontalBox);
            for (auto C:Samples)
                Swatches->AddSlot().FillWidth(1)[ SNew(SBox).HeightOverride(Illustration ? 8.f : 22.f)
                    [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(C) ] ];
            Face->AddSlot().AutoHeight().Padding(0,0,0,4)[ Swatches ];
        }
        Face->AddSlot().AutoHeight()
        [ SNew(SBox).HeightOverride(25*Ink->Scale)
            [ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
                [ Text((Chosen ? TEXT("✓  ") : TEXT(""))+Label,Chosen ? Ink->Brass : Ink->Ivory) ] ] ];
        auto B=SNew(SButton).IsEnabled(Enabled).ContentPadding(FMargin(9,5))
            .ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
            .OnClicked_Lambda([Weak=SharedThis(this).ToWeakPtr(),Key,Version=LayoutVersion,Act=MoveTemp(Act)]{
                const auto Self=Weak.Pin();
                if (!Self || !FitActionCurrent(Self->Closed,Self->LayoutVersion,Version)) return FReply::Handled();
                Self->Focus.Wanted=Key;
                Act();
                return FReply::Handled();
            })[ Face ];
        Buttons.Add(FChoice{Key,B});
        return SNew(SBorder).Padding(2).BorderImage(White).BorderBackgroundColor_Lambda([this,Weak=B.ToWeakPtr()]{
            auto Item=Weak.Pin();
            return Item && (Item->HasAnyUserFocus().IsSet() || Item->IsHovered()) ? Ink->Brass : Ink->Deep;
        })[ SNew(SBorder).BorderImage(White).Padding(0).BorderBackgroundColor(Chosen ? Ink->Pine : Ink->Sea)[ B ] ];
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
    }
    bool Start()
    {
        Camera=UFreeGazeCamera::Find(Player->PC.Get());
        if (!Camera.IsValid() || Camera->InspectModal.IsBound() || Fitting.Begin(Player->PC.Get())!=Result::Ok ||
            Fitting.Read(Data)!=Result::Ok) return false;
        View=MakeShared<FIdentityInspection>();
        View->Coast=Player->Island();
        View->Subject=Player->PC->GetPawn();
        View->FrameBrim=Data.Draft.Id[Identity::Hat]!=0;
        View->OnObstructed=[Weak=SharedThis(this).ToWeakPtr()](bool){
            if (const auto Self=Weak.Pin()) Self->Message();
        };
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
        if (!Camera.IsValid() || !Camera->InspectModal.IsBoundToObject(View.Get()) || !Player->PC.IsValid() ||
            Player->PC->GetPawn()!=View->Subject.Get() || Player->Island()!=View->Coast.Get() ||
            Player->PC->FirstPersonWalk() || Player->PC->GetViewTarget()!=View->Subject.Get())
        { Leave(false); return EActiveTimerReturnType::Stop; }
        return EActiveTimerReturnType::Continue;
    }
    bool SupportsKeyboardFocus() const override { return true; }
    FReply OnPreviewKeyDown(const FGeometry&,const FKeyEvent& E) override
    {
        if (Closed) return FReply::Handled();
        const auto K=E.GetKey();
        if (K==EKeys::Escape || K==EKeys::Gamepad_FaceButton_Right)
        {
            if (!E.IsRepeat()) { if (Naming) CancelName(); else Leave(false); }
        }
        else if (Naming) return FReply::Unhandled();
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
        if (Event.GetKey()!=EKeys::Gamepad_RightX || Closed) return FReply::Unhandled();
        if (FMath::Abs(Event.GetAnalogValue())>.6f && FPlatformTime::Seconds()>=NextAxis)
        {
            Identity::Creator::StepBearing(*View,Event.GetAnalogValue()>0 ? 1 : -1);
            NextAxis=FPlatformTime::Seconds()+.11;
        }
        return FReply::Handled();
    }
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent& E) override
    {
        if (E.GetEffectingButton()!=EKeys::LeftMouseButton || Naming || Closed) return FReply::Handled();
        Drag=0.f;
        return FReply::Handled().CaptureMouse(SharedThis(this));
    }
    FReply OnMouseButtonUp(const FGeometry&,const FPointerEvent&) override { return FReply::Handled().ReleaseMouseCapture(); }
    FReply OnMouseMove(const FGeometry&,const FPointerEvent& E) override
    {
        if (!HasMouseCapture() || Closed) return FReply::Unhandled();
        Drag+=E.GetCursorDelta().X;
        const int Steps=int(Drag/24.f);
        Drag-=Steps*24.f;
        if (Steps) Identity::Creator::StepBearing(*View,Steps);
        return FReply::Handled();
    }
    FReply OnMouseWheel(const FGeometry&,const FPointerEvent& E) override
    {
        if (View && !Naming) Identity::Creator::SelectFrame(*View,Frame(FMath::Clamp(
            (View->Frame==3 ? 0 : View->Frame)+(E.GetWheelDelta()>0 ? 1 : -1),0,2)));
        return FReply::Handled();
    }
};
}
