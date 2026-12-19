#pragma once

#include "CreatorDraft.h"
#include "ExplorerIdentity.h"

struct FStreamableHandle;
struct FIdentityInspection;
class AHorizonController;
class UIdentityFitting;
class AIsland;

namespace Identity
{
// Updates only the existing inspection indices. These commands never acquire
// camera ownership or imply that the resulting view is unobstructed.
namespace Creator
{
bool SelectFrame(FIdentityInspection& View,EFrame Frame);
bool SelectBearing(FIdentityInspection& View,int Bearing);
bool StepFrame(FIdentityInspection& View,int Steps);
bool StepBearing(FIdentityInspection& View,int Steps);
}

// Read-only catalogue metadata. Availability is specific to the current wearer.
// An absent swatch means a shape, a removal or an untinted piece.
struct FCreatorOption
{
    ESlot Slot;
    int Item;
    const TCHAR* Label;
    TOptional<FLinearColor> Swatch;
    bool bRemoves;
    bool bAvailable;
};

struct FCreatorPreset
{
    int Index;
    const TCHAR* Label;
    FLook Appearance; // combine with Draft via Dress for a clothed comparison
};

struct FCreatorState
{
    FLook Saved, Draft;
    TOptional<FLook> Previous;
    TArray<FOutfit> Outfits; // local draft, clothing only
    FGuestFit::EState Status=FGuestFit::EState::Current;
    bool bDirty=false;
    ECreatorResult UndoStatus=ECreatorResult::NoUndo;
    FLinearColor BootDye=FLinearColor::White;
    FLinearColor CapeDye=FLinearColor::White;
    bool bCanEquipPack=false;
    bool bPortraitForms=false;
    bool bPreviewing=false;

    TOptional<FCreatorOption> Option(int Slot,int Item) const;
    static TOptional<FCreatorPreset> Preset(int Index);
    bool CanFit(const FLook& Look) const { return Look.Pack()!=0 && (!Look.Id[TrailPack] || bCanEquipPack) &&
        (bPortraitForms || (Look.Id[Face]<3 && Look.Id[Cut]<3)); }
};

// One stable instance per local modal on the game thread. Wayfinder owns entry,
// focus and the approved inspection view. Discard on any exit, including lost
// inspection context. Read after actions/context changes, never from paint.
class FCreatorFitting final
{
public:
    FCreatorFitting()=default;
    FCreatorFitting(const FCreatorFitting&)=delete;
    FCreatorFitting& operator=(const FCreatorFitting&)=delete;
    ~FCreatorFitting();

    static ECreatorResult Availability(AHorizonController* Owner);
    ECreatorResult Begin(AHorizonController* Owner);
    ECreatorResult Read(FCreatorState& Out);
    bool Current() { return Check()==ECreatorResult::Ok; }
    ECreatorResult Select(int Slot,int Item);
    ECreatorResult Preset(int Index);
    ECreatorResult Shuffle();
    ECreatorResult ResetAppearance() { return Preset(0); }
    ECreatorResult ResetClothes();
    ECreatorResult Previous();
    ECreatorResult TryOn(int Index);
    ECreatorResult SaveAs(const FString& Name);
    ECreatorResult Rename(int Index,const FString& Name);
    ECreatorResult Replace(int Index);
    ECreatorResult Undo();
    ECreatorResult Apply();
    void Discard();

private:
    TWeakObjectPtr<AHorizonController> Controller;
    TWeakObjectPtr<AIsland> Island;
    FGuid World;
    TWeakObjectPtr<UIdentityFitting> Target;
    TSharedPtr<FStreamableHandle> PackPreparation;
    Creator::TDraft<FProfile,TArray<FProfile>> Draft;

    static ECreatorResult Resolve(AHorizonController* Owner,UIdentityFitting*& Fit,AIsland*& Coast);
    ECreatorResult Check();
    void Release();
};
}
