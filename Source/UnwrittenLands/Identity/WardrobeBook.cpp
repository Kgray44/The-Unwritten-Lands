#include "IdentityFitting.h"
#include "../UI/WayfinderMenu.h"
#include "../UI/WayfinderLens.h"
#include "../Equipment/FieldCamera.h"
#include "../Character/ExplorerGear.h"
#include "Engine/AssetManager.h"
#include "EngineUtils.h"
#include "Engine/StreamableManager.h"
#include "../Camera/FreeGazeCamera.h"
#include "Camera/PlayerCameraManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/Text/SMultiLineEditableText.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Styling/CoreStyle.h"

struct FIdentityDraft
{
    enum ELeaf { Main, Portrait, Layers, Saved } Leaf=Main;
    TWeakObjectPtr<UIdentityFitting> Fit;
    TSharedPtr<FIdentityInspection> View;
    TWeakObjectPtr<UFreeGazeCamera> Gaze;
    TSharedPtr<FStreamableHandle> PackPreparation;
    Identity::FProfile Book;
    TArray<Identity::FLook> History;
    int Selected=0;
    bool Rename=false;
    FString Message;
    TMap<int32,FLinearColor> Samples;
};

TSharedRef<SWidget> SWayfinderMenu::WardrobeSample(int32 Row) const
{
    const auto* Dye=Fitting ? Fitting->Samples.Find(Row) : nullptr;
    if (!Dye) return SNullWidget::NullWidget;
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    return SNew(SBox).WidthOverride(34.f).HeightOverride(17.f).Padding(FMargin(0,0,8,0))
        [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(Session->HUD->Brass).Padding(1)
            [ SNew(SBorder).BorderImage(White).BorderBackgroundColor(*Dye).Padding(0) ] ];
}

void SWayfinderMenu::WardrobeEntry()
{
    auto* PC=Session->PC.Get();
    auto* Fit=UIdentityFitting::ForMenu(PC);
    auto* Rig=UFreeGazeCamera::Find(PC);
    if (!Fit || !Rig || Rig->InspectModal.IsBound() || !Session->Lens.IsValid() || Session->FrontDoor) return;
    // In the field book a null action is collapsed. Return to walking
    // with the relevant bound key visible, even after the book closes.
    auto Explain=[this](const FString& Caption,const FString& Help){
        Add(TEXT("Wardrobe"),[this,Help]{
            auto* HUD=Session->HUD.Get();
            HUD->CloseFieldMenu();
            HUD->Notify(Help);
        },Caption);
        Rows.Last().Hint=Help;
    };
    if (!Fit->Writable())
    {
        Explain(TEXT("Profile unreadable"),TEXT("The wardrobe file could not be read. It has been left untouched."));
        return;
    }
    if (PC->FirstPersonWalk())
    {
        const auto Action=TEXT("Third person · ")+PC->KeyLabel(EKeys::V);
        Explain(Action,Action+TEXT(". Return to the trail, then reopen Wardrobe."));
        return;
    }
    using EStatus=Identity::FGuestFit::EState;
    const auto Status=Fit->FitStatus();
    Add(TEXT("Wardrobe"),[this]{
        auto* Owner=Session->PC.Get();
        auto* Target=UIdentityFitting::ForMenu(Owner);
        if (!Target || !Target->Writable()) { Show(EFieldPage::Home,HomeRow); return; }
        auto* Gaze=UFreeGazeCamera::Find(Owner);
        const auto Now=Target->FitStatus();
        auto* Kit=Owner->GetPawn()->FindComponentByClass<UFieldCamera>();
        // Opening the book interrupts the camera on its next tick. Check
        // at selection time so the player never re-equips it by mistake.
        if (Kit && Kit->ConsumesInspect())
        {
            auto* HUD=Session->HUD.Get();
            HUD->CloseFieldMenu();
            HUD->Notify(TEXT("Release the camera controls and reopen Wardrobe."));
            return;
        }
        if (!Gaze || Gaze->InspectModal.IsBound() || Owner->FirstPersonWalk() || Now==EStatus::Applying)
        {
            Show(EFieldPage::Home,HomeRow);
            return;
        }
        const auto View=MakeShared<FIdentityInspection>();
        Fitting=MakeShared<FIdentityDraft>();
        Fitting->Fit=Target;
        Fitting->Book=Target->Profile();
        if (Now==EStatus::SavedOnly)
        {
            Fitting->Message=Target->Preview(Fitting->Book.Active) ?
                TEXT("Previewing the look saved on this device. Apply to try again with the host.") :
                TEXT("Your saved look is unavailable here. Change clothing or discard to keep the file.");
        }
        // The first direct pack selection paid for a synchronous mesh load.
        // Prepare only while fitting. Gear remains responsible for attachment.
        const auto* Carrier=Owner->GetPawn()->FindComponentByClass<UExplorerGear>();
        if (Target->HasPackChoice() && Carrier && !Carrier->PackMesh && !Carrier->Pack &&
            UAssetManager::IsInitialized())
        {
            Fitting->PackPreparation=UAssetManager::GetStreamableManager().RequestAsyncLoad(
                FSoftObjectPath(TEXT("/Game/UnwrittenLands/Characters/SM_TrailPack.SM_TrailPack")));
        }
        Identity::FLook Clothes;
        Clothes.Dress(Fitting->Book.Active);
        for (int I=0; I<Fitting->Book.Outfits.Num(); ++I)
            if (Clothes==Fitting->Book.Outfits[I].Clothes) { Fitting->Selected=I; break; }
        Fitting->View=View;
        View->Subject=Owner->GetPawn();
        TActorIterator<AIsland> Island(Owner->GetWorld());
        if (Island) View->Coast=*Island;
#if WITH_EDITOR
        Target->ReviewView=View;
#endif
        TWeakPtr<SWayfinderMenu> Weak=SharedThis(this);
        View->OnObstructed=[Weak](bool Obstructed){
            const auto Menu=Weak.Pin();
            if (!Menu || !Menu->Fitting || Menu->Page!=EFieldPage::Wardrobe || !Menu->Description) return;
            Menu->Description->SetText(FText::FromString(Obstructed ?
                FString(TEXT("View blocked. Rotate, inspect closer or move to open ground.")) : Menu->Detail));
        };
        Fitting->Gaze=Gaze;
        Gaze->InspectModal.BindSP(View,&FIdentityInspection::Inspect);
        Session->HUD->SetActionBook(true);
        Show(EFieldPage::Wardrobe);
    },Status==EStatus::Applying ? TEXT("Checking with host") :
        Status==EStatus::SavedOnly ? TEXT("Saved on device") : TEXT("Appearance & outfits"));
    Rows.Last().Hint=Status==EStatus::Applying ? TEXT("Your last change is still arriving. Select again to check the fit.") :
        Status==EStatus::SavedOnly ? TEXT("The host has not applied your saved look. Preview it and choose Apply to retry.") :
        TEXT("Try on a different look, turn to inspect the fit and save outfits on this device.");
}

void SWayfinderMenu::CloseWardrobe()
{
    if (!Fitting) return;
    if (Fitting->Fit.IsValid()) Fitting->Fit->Revert();
    if (Fitting->Gaze.IsValid() && Fitting->Gaze->InspectModal.IsBoundToObject(Fitting->View.Get()))
        Fitting->Gaze->InspectModal.Unbind();
    if (Session->HUD.IsValid()) Session->HUD->SetActionBook(false);
    Fitting.Reset();
    OutfitName.Reset();
}

void SWayfinderMenu::WardrobeBack()
{
    FocusMenu();
    if (Page==EFieldPage::OutfitName)
    {
        OutfitName.Reset();
        Show(EFieldPage::Wardrobe);
    }
    else if (Fitting->Leaf!=FIdentityDraft::Main)
    {
        const int Previous=int(Fitting->Leaf)-1;
        Fitting->Leaf=FIdentityDraft::Main;
        if (Fitting->View.IsValid()) Fitting->View->Frame=0;
        Show(EFieldPage::Wardrobe,Previous);
    }
    else
    {
        CloseWardrobe();
        Show(EFieldPage::Home,HomeRow);
    }
}

void SWayfinderMenu::WardrobePage()
{
    using namespace Identity;
    using DraftType=FIdentityDraft;
    if (!Fitting || !Fitting->Fit.IsValid() || !Fitting->View.IsValid() ||
        Fitting->Fit.Get()!=UIdentityFitting::ForMenu(Session->PC.Get()))
    {
        Title=TEXT("Fitting interrupted");
        Add(TEXT("Return"),[this]{CloseWardrobe(); Show(EFieldPage::Home,HomeRow);});
        return;
    }
    auto& State=*Fitting;
    State.Samples.Reset();
    auto& Look=State.Book.Active;
    auto& Sets=State.Book.Outfits;
    Kicker=TEXT("WINDWARD     /     DRESSING ROOM");
    auto PreviewLook=[this,Was=Look]{
        if (!Fitting->Fit.IsValid() || !Fitting->Fit->Preview(Fitting->Book.Active))
        {
            Fitting->Book.Active=Was;
            Fitting->Message=TEXT("This fitting is unavailable here. Your previous look is still on.");
            return false;
        }
        if (Was!=Fitting->Book.Active)
        {
            if (Fitting->History.Num()>=24) Fitting->History.RemoveAt(0);
            Fitting->History.Add(Was);
        }
        return true;
    };
    auto Change=[this,PreviewLook](int Row){
        PreviewLook();
        Show(Page,Row);
    };
    auto Apply=[this]{
        if (Fitting->Fit.IsValid() && Fitting->Fit->Commit(Fitting->Book))
        {
            // Keep the applied local look until replication catches up.
            Fitting->Fit.Reset();
            CloseWardrobe();
            Session->HUD->CloseFieldMenu();
        }
        else
        {
            Fitting->Message=TEXT("Could not save. The profile may have changed. Your draft is still here.");
            Show(Page,Focus);
        }
    };
    auto Name=[this](bool Rename){
        Fitting->Rename=Rename;
        OutfitName=Rename ? Fitting->Book.Outfits[Fitting->Selected].Name : FString();
        Show(EFieldPage::OutfitName);
        Choose(0);
        // The usual rename action replaces the old text on the first key.
        // Keep this local to outfits so a field note retains its caret.
        if (Rename && Editor) Editor->SelectAllText();
    };
    if (Page==EFieldPage::OutfitName)
    {
        Title=State.Rename ? TEXT("Rename outfit") : TEXT("Name this outfit");
        Detail=TEXT("Use up to 20 letters, numbers or spaces. Names stay on this device. Enter finishes typing.");
        Add(TEXT("Edit name"),[this]{ FSlateApplication::Get().SetKeyboardFocus(Editor,EFocusCause::SetDirectly); });
        Add(State.Rename ? TEXT("Rename") : TEXT("Keep outfit"),[this]{
            FocusMenu();
            auto& D=*Fitting;
            const FString Clean=OutfitName.TrimStartAndEnd();
            if (!D.Book.NameAvailable(Clean,D.Rename ? D.Selected : INDEX_NONE))
            {
                D.Message=TEXT("Choose a unique name with 1 to 20 letters, numbers or spaces.");
                Show(Page);
                return;
            }
            if (D.Rename) D.Book.Outfits[D.Selected].Name=Clean;
            else
            {
                FLook Clothes;
                Clothes.Dress(D.Book.Active);
                D.Selected=D.Book.Outfits.Add({Clean,Clothes});
            }
            D.Message=TEXT("Saved in the draft. Wear & return puts on this outfit and saves all edits.");
            D.Leaf=DraftType::Saved;
            OutfitName.Reset();
            Show(EFieldPage::Wardrobe);
        });
        Add(TEXT("Cancel"),[this]{Back();});
    }
    else
    {
        auto Inspect=[&]{
            static const TCHAR* Frames[]={TEXT("Full length"),TEXT("Shoulders"),TEXT("Face"),TEXT("Boots")};
            Choice(TEXT("Inspect"),[this](int StepBy){
                if (!Fitting->View.IsValid()) return;
                auto& Framing=Fitting->View->Frame;
                Framing=(Framing+StepBy+4)%4;
                Show(Page,Focus);
            },Frames[State.View->Frame]);
            Choice(TEXT("Rotate"),[this](int StepBy){
                if (!Fitting->View.IsValid()) return;
                auto& Angle=Fitting->View->Bearing;
                Angle=(Angle+StepBy+24)%24;
                Show(Page,Focus);
            },FString::Printf(TEXT("%d°"),State.View->Bearing*15));
        };
        auto Option=[&](ESlot Slot,const TCHAR* Label){
            Choice(Label,[this,Slot,Change](int Direction){
                Fitting->Book.Active.Step(Slot,Direction);
                Change(Focus);
            },Options(Slot)[Look.Id[Slot]].Label);
            const auto Tint=Options(Slot)[Look.Id[Slot]].Tint;
            if (Tint!=FLinearColor::White) State.Samples.Add(Rows.Num()-1,Tint);
        };
        switch (State.Leaf)
        {
        case DraftType::Main:
        {
            Title=TEXT("Wardrobe");
            Detail=TEXT("Try changes in the light here. Apply or Wear & return saves all edits. Back discards this fitting.");
            auto Enter=[this](DraftType::ELeaf Leaf){
                Fitting->Leaf=Leaf;
                if (!Fitting->View.IsValid()) return;
                Fitting->View->Frame=Leaf==DraftType::Portrait ? 2 : 0;
                Show(Page);
            };
            Add(TEXT("Appearance"),[Enter]{ Enter(DraftType::Portrait); },Options(Hair)[Look.Id[Hair]].Label);
            Add(TEXT("Clothing"),[Enter]{ Enter(DraftType::Layers); },Options(Coat)[Look.Id[Coat]].Label);
            Add(TEXT("My outfits"),[Enter]{ Enter(DraftType::Saved); },FString::Printf(TEXT("%d / %d"),Sets.Num(),FProfile::Capacity));
            Inspect();
            if (!State.History.IsEmpty()) Add(TEXT("Undo change"),[this]{
                if (Fitting->Fit.IsValid() && Fitting->Fit->Preview(Fitting->History.Last()))
                    Fitting->Book.Active=Fitting->History.Pop();
                else Fitting->Message=TEXT("That look is unavailable here.");
                Show(Page,0);
            });
            if (State.Book.Previous) Add(TEXT("Previous look"),[this,Change]{
                Fitting->Book.Active=Fitting->Book.Previous.GetValue();
                Change(Focus);
            });
            Add(TEXT("Apply & return"),Apply);
            Add(TEXT("Discard changes"),[this]{ Back(); });
            break;
        }
        case DraftType::Portrait:
        {
            Title=TEXT("Appearance");
            Detail=TEXT("Presets change just your appearance. Clothing and saved outfits stay as they are.");
            static const TCHAR* Presets[]={TEXT("Wren"),TEXT("Ash"),TEXT("Sorrel"),TEXT("Mist"),TEXT("Alder"),TEXT("Flax")};
            FLook FaceOnly=Look;
            FaceOnly.Dress({});
            int Index=INDEX_NONE;
            for (int I=0; I<6; ++I) if (FaceOnly==FLook::Preset(I)) Index=I;
            Choice(TEXT("Preset"),[this,Index,Change](int Direction){
                auto& Now=Fitting->Book.Active;
                auto Next=FLook::Preset(Index<0 ? (Direction>0 ? 0 : 5) : (Index+6+Direction)%6);
                Next.Dress(Now);
                Now=Next;
                Change(Focus);
            },Index<0 ? TEXT("Custom") : Presets[Index]);
            Option(Skin,TEXT("Skin tone"));
            Option(Face,TEXT("Face width"));
            Option(Eyes,TEXT("Eyes"));
            Option(Brows,TEXT("Eyebrows"));
            Option(Hair,TEXT("Hair colour"));
            Option(Cut,TEXT("Hair tips"));
            Inspect();
            Add(TEXT("Randomise"),[this,Change]{ Fitting->Book.Active.Shuffle(); Change(Focus); });
            Add(TEXT("Reset appearance"),[this,Change]{
                FLook First;
                First.Dress(Fitting->Book.Active);
                Fitting->Book.Active=First;
                Change(Focus);
            });
            Add(TEXT("Done"),[this]{Back();});
            break;
        }
        case DraftType::Layers:
            Title=TEXT("Clothing");
            Detail=Look.Id[TrailPack] ? TEXT("Rotate to 180° to see the pack. Choose Shoulders for a closer look.") :
                TEXT("Change a piece to try it on. The base jacket and shoes remain under fitted layers.");
            Option(Coat,TEXT("Outer layer"));
            Option(Footwear,TEXT("Footwear"));
            Option(Mantle,TEXT("Cloak"));
            Option(Hat,TEXT("Hat"));
            if (State.Fit->HasPackChoice() || Look.Id[TrailPack]) Option(TrailPack,TEXT("Backpack"));
            Inspect();
            if (Sets.Num()<FProfile::Capacity) Add(TEXT("Save as outfit"),[Name]{ Name(false); });
            Add(TEXT("Restore trail clothes"),[this,Change]{ Fitting->Book.Active.Dress({}); Change(Focus); });
            Add(TEXT("Done"),[this]{Back();});
            break;
        case DraftType::Saved:
            Title=TEXT("My outfits");
            Detail=TEXT("Save the clothes you’re wearing now. Outfits leave your face and hair unchanged.");
            if (!Sets.IsEmpty())
            {
                Choice(TEXT("Outfit"),[this](int Direction){
                    auto& D=*Fitting;
                    const int N=D.Book.Outfits.Num();
                    D.Selected=(D.Selected+N+Direction)%N;
                    Show(Page,Focus);
                },Sets[State.Selected].Name);
                const auto& Kit=Sets[State.Selected].Clothes;
                FLook Current;
                Current.Dress(Look);
                const bool AvailableHere=!Kit.Id[TrailPack] || State.Fit->HasPackChoice();
                Detail=FString::Printf(TEXT("%s · %s · %s · %s · %s"),
                    Options(Coat)[Kit.Id[Coat]].Label, Options(Footwear)[Kit.Id[Footwear]].Label,
                    Kit.Id[Mantle]==1 ? TEXT("No cloak") : Options(Mantle)[Kit.Id[Mantle]].Label,
                    Kit.Id[Hat] ? Options(Hat)[Kit.Id[Hat]].Label : TEXT("Bare head"),
                    !Kit.Id[TrailPack] ? TEXT("No pack") : AvailableHere ? TEXT("Trail pack") : TEXT("Pack unavailable"));
                // Preview and save share a single fitting. Failed preparation
                // must never commit the preceding outfit under this name.
                auto Wear=[this,PreviewLook,Apply](bool Save){
                    auto& D=*Fitting;
                    const auto& Selected=D.Book.Outfits[D.Selected];
                    D.Book.Active.Dress(Selected.Clothes);
                    if (PreviewLook())
                    {
                        if (Save) { Apply(); return; }
                        D.Message=TEXT("Trying on ")+Selected.Name+TEXT(". Your face and hair stay the same.");
                    }
                    Show(Page,Focus);
                };
                Add(TEXT("Try on"),[Wear]{ Wear(false); },Current==Kit && AvailableHere ? TEXT("In view") : TEXT("Preview only"));
                Add(TEXT("Wear & return"),[Wear]{ Wear(true); },TEXT("Save all edits"));
                Add(TEXT("Rename selected"),[Name]{ Name(true); });
                Add(TEXT("Replace with current"),[this]{
                    auto& D=*Fitting;
                    D.Book.Outfits[D.Selected].Clothes.Dress(D.Book.Active);
                    D.Message=TEXT("Replaced in draft. Discard changes to undo.");
                    Show(Page,Focus);
                });
            }
            if (Sets.Num()<FProfile::Capacity) Add(TEXT("Save current outfit"),[Name]{ Name(false); });
            Inspect();
            Add(TEXT("Done"),[this]{Back();});
            break;
        }
    }
    if (Look.Id[TrailPack] && !State.Fit->HasPackChoice())
        Detail=TEXT("Trail pack unavailable. Turn it off under Clothing to save, or discard to preserve the outfit.");
    State.View->FrameBrim=Look.Id[Hat]!=0;
    State.View->Evaluated=false;
    if (!State.Message.IsEmpty())
    {
        Detail=State.Message;
        State.Message.Reset();
    }
}
