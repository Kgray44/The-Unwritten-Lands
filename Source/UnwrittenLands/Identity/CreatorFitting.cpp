#include "CreatorFitting.h"
#include "IdentityFitting.h"
#include "../Horizon.h"
#include "../Equipment/FieldCamera.h"
#include "../Character/ExplorerGear.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

namespace Identity
{
bool Creator::SelectFrame(FIdentityInspection& View,EFrame Frame)
{
    const int Index=static_cast<int>(Frame);
    if (Index<0 || Index>=FrameCount) return false;
    View.Frame=Index;
    return true;
}

bool Creator::SelectBearing(FIdentityInspection& View,int Bearing)
{
    if (Bearing<0 || Bearing>=BearingCount) return false;
    View.Bearing=Bearing;
    return true;
}

bool Creator::StepFrame(FIdentityInspection& View,int Steps)
{
    return StepInspection<FrameCount>(View.Frame,Steps);
}

bool Creator::StepBearing(FIdentityInspection& View,int Steps)
{
    return StepInspection<BearingCount>(View.Bearing,Steps);
}

TOptional<FCreatorOption> FCreatorState::Option(int Slot,int Item) const
{
    if (!Creator::ValidOption(Slot,Item)) return {};
    const ESlot Key=static_cast<ESlot>(Slot);
    if (!bPortraitForms && (Key==Face || Key==Cut) && Item>=3) return {};
    const auto& Value=Options(Key)[Item];
    FCreatorOption Entry{Key,Item,Value.Label,{},Creator::Removes(Key,Item),
        Key!=TrailPack || !Item || bCanEquipPack};
    if (Key==Footwear && Item==0) Entry.Swatch=BootDye;
    else if (Key==Mantle && Item==0) Entry.Swatch=CapeDye;
    else if (Creator::HasSwatch(Key,Item)) Entry.Swatch=Value.Tint;
    return Entry;
}

TOptional<FCreatorPreset> FCreatorState::Preset(int Index)
{
    static const TCHAR* const Names[]={TEXT("Wren"),TEXT("Ash"),TEXT("Sorrel"),TEXT("Mist"),TEXT("Alder"),TEXT("Flax"),
        TEXT("Rowan"),TEXT("Heron"),TEXT("Sedge")};
    static_assert(UE_ARRAY_COUNT(Names)==Creator::PresetCount);
    if (Index<0 || Index>=Creator::PresetCount) return {};
    return FCreatorPreset{Index,Names[Index],FLook::Preset(Index)};
}

FCreatorFitting::~FCreatorFitting()
{
    Discard();
}

ECreatorResult FCreatorFitting::Resolve(AHorizonController* Owner,UIdentityFitting*& Fit,AIsland*& Coast)
{
    if (!IsValid(Owner) || !Owner->IsLocalController() || !Owner->GetLocalPlayer() ||
        !Owner->GetWorld() || !IsValid(Owner->GetPawn()) || Owner->GetPawn()->IsActorBeingDestroyed())
        return ECreatorResult::Unavailable;
    if (Owner->FirstPersonWalk()) return ECreatorResult::ThirdPersonRequired;
    Fit=UIdentityFitting::ForMenu(Owner);
    if (!IsValid(Fit) || !Fit->HasBegunPlay()) return ECreatorResult::Unavailable;
    if (!Fit->Writable()) return ECreatorResult::Unreadable;
    const auto* Kit=Owner->GetPawn()->FindComponentByClass<UFieldCamera>();
    if (Kit && Kit->ConsumesInspect()) return ECreatorResult::CameraInUse;
    TActorIterator<AIsland> It(Owner->GetWorld());
    if (!It || !It->Ready || It->IsShowcase() || !It->WorldId.IsValid()) return ECreatorResult::Unavailable;
    Coast=*It;
    if (Fit->FitStatus()==FGuestFit::EState::Applying) return ECreatorResult::Pending;
    return ECreatorResult::Ok;
}

ECreatorResult FCreatorFitting::Availability(AHorizonController* Owner)
{
    UIdentityFitting* Fit=nullptr;
    AIsland* Coast=nullptr;
    const auto Result=Resolve(Owner,Fit,Coast);
    if (Result!=ECreatorResult::Ok) return Result;
    return Fit->ActiveCreator || Fit->bEditing ? ECreatorResult::Busy : ECreatorResult::Ok;
}

ECreatorResult FCreatorFitting::Begin(AHorizonController* Owner)
{
    if (Draft.IsOpen()) return ECreatorResult::Busy;
    UIdentityFitting* Fit=nullptr;
    AIsland* Coast=nullptr;
    const auto Result=Resolve(Owner,Fit,Coast);
    if (Result!=ECreatorResult::Ok) return Result;
    if (Fit->ActiveCreator || Fit->bEditing) return ECreatorResult::Busy;
    Controller=Owner;
    Island=Coast;
    World=Coast->WorldId;
    Target=Fit;
    Fit->ActiveCreator=&Draft;
    Fit->StreamPortraitForms();
    // Warm the optional mesh only for this fitting. Gear still chooses its
    // authored override, validates the mount and owns the actual attachment.
    const auto* Gear=Owner->GetPawn()->FindComponentByClass<UExplorerGear>();
    if (Fit->HasPackChoice() && Gear && !Gear->PackMesh && !Gear->Pack && UAssetManager::IsInitialized())
    {
        PackPreparation=UAssetManager::GetStreamableManager().RequestAsyncLoad(
            FSoftObjectPath(TEXT("/Game/UnwrittenLands/Characters/SM_TrailPack.SM_TrailPack")));
    }
    const auto& Saved=Fit->Profile().Active;
    const auto Started=Draft.Begin(*Fit,Fit->HasPortraitForms() || (Saved.Id[Face]<3 && Saved.Id[Cut]<3));
    if (Started!=ECreatorResult::Ok) Release();
    return Started;
}

ECreatorResult FCreatorFitting::Check()
{
    if (!Draft.IsOpen()) return ECreatorResult::Closed;
    UIdentityFitting* Fit=nullptr;
    AIsland* Coast=nullptr;
    const auto Result=Resolve(Controller.Get(),Fit,Coast);
    if (Result==ECreatorResult::Ok && Fit==Target.Get() && Fit->ActiveCreator==&Draft &&
        Coast==Island.Get() && Coast->WorldId==World && Draft.Current(Fit->Profile()))
        return ECreatorResult::Ok;
    Discard();
    return Result==ECreatorResult::Ok ? ECreatorResult::Interrupted : Result;
}

ECreatorResult FCreatorFitting::Read(FCreatorState& Out)
{
    Out=FCreatorState{};
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    const auto& Book=Draft.Read();
    Out.Saved=Target->Profile().Active;
    Out.Draft=Book.Active;
    Out.Previous=Book.Previous;
    Out.Outfits=Book.Outfits;
    Out.Status=Target->FitStatus();
    Out.bDirty=!Draft.Same(Target->Profile(),Book);
    Out.bCanEquipPack=Target->HasPackChoice();
    Out.bPortraitForms=Target->HasPortraitForms();
    Out.UndoStatus=Draft.UndoStatus(Out.bCanEquipPack,Out.bPortraitForms);
    Out.BootDye=Target->BootDye;
    Out.CapeDye=Target->CapeDye;
    Out.bPreviewing=Draft.HasPreview();
    return ECreatorResult::Ok;
}

ECreatorResult FCreatorFitting::Select(int Slot,int Item)
{
    const auto Result=Check();
    return Result==ECreatorResult::Ok ? Draft.Select(*Target.Get(),Slot,Item) : Result;
}

ECreatorResult FCreatorFitting::Preset(int Index)
{
    const auto Result=Check();
    return Result==ECreatorResult::Ok ? Draft.Preset(*Target.Get(),Index) : Result;
}

ECreatorResult FCreatorFitting::Shuffle()
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    auto Next=Draft.Read();
    Next.Active.Shuffle();
    if (!Target->HasPortraitForms())
    {
        Next.Active.Id[Face]%=3;
        Next.Active.Id[Cut]%=3;
        if (Next.Active==Draft.Read().Active) Next.Active.Step(Eyes,1);
    }
    return Draft.Change(*Target.Get(),Next);
}

ECreatorResult FCreatorFitting::ResetClothes()
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    auto Next=Draft.Read();
    Next.Active.Dress({});
    return Draft.Change(*Target.Get(),Next);
}

ECreatorResult FCreatorFitting::Previous()
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    auto Next=Draft.Read();
    if (!Next.Previous) return ECreatorResult::InvalidChoice;
    Next.Active=Next.Previous.GetValue();
    return Draft.Change(*Target.Get(),Next);
}

ECreatorResult FCreatorFitting::TryOn(int Index)
{
    const auto Result=Check();
    return Result==ECreatorResult::Ok ? Draft.TryOn(*Target.Get(),Index) : Result;
}

ECreatorResult FCreatorFitting::SaveAs(const FString& Name)
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    auto Next=Draft.Read();
    if (Next.Outfits.Num()>=FProfile::Capacity) return ECreatorResult::Full;
    if (!Next.NameAvailable(Name)) return ECreatorResult::InvalidName;
    FLook Clothes;
    Clothes.Dress(Next.Active);
    Next.Outfits.Add({Name,Clothes});
    return Draft.Change(*Target.Get(),Next);
}

ECreatorResult FCreatorFitting::Rename(int Index,const FString& Name)
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    auto Next=Draft.Read();
    if (!Next.Outfits.IsValidIndex(Index)) return ECreatorResult::InvalidChoice;
    if (!Next.NameAvailable(Name,Index)) return ECreatorResult::InvalidName;
    Next.Outfits[Index].Name=Name;
    return Draft.Change(*Target.Get(),Next);
}

ECreatorResult FCreatorFitting::Replace(int Index)
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    auto Next=Draft.Read();
    if (!Next.Outfits.IsValidIndex(Index)) return ECreatorResult::InvalidChoice;
    Next.Outfits[Index].Clothes.Dress(Next.Active);
    return Draft.Change(*Target.Get(),Next);
}

ECreatorResult FCreatorFitting::Undo()
{
    const auto Result=Check();
    return Result==ECreatorResult::Ok ? Draft.Undo(*Target.Get()) : Result;
}

ECreatorResult FCreatorFitting::Apply()
{
    const auto Result=Check();
    if (Result!=ECreatorResult::Ok) return Result;
    const auto Receipt=Draft.Apply(*Target.Get());
    if (Receipt==ECreatorResult::Stored) Release();
    return Receipt;
}

void FCreatorFitting::Release()
{
    if (Target.IsValid() && Target->ActiveCreator==&Draft)
    {
        Target->ActiveCreator=nullptr;
        Target->ReleaseIdlePortraits();
    }
    PackPreparation.Reset();
    Target.Reset();
    Island.Reset();
    World.Invalidate();
    Controller.Reset();
}

void FCreatorFitting::Discard()
{
    // A possession change can already have restored the component and started
    // a new session. Never revert a different owner's preview on late teardown.
    UIdentityFitting* Fit=Target.Get();
    Draft.Discard(Fit && Fit->ActiveCreator==&Draft ? Fit : nullptr);
    Release();
}
}
