#pragma once

#include "FittingIds.h"
#include "GuestFit.h"

namespace Identity
{
// Stored is a local receipt only. Observe FGuestFit::EState separately.
enum class ECreatorResult
{
    Ok, Stored, Closed, Busy, Unavailable, ThirdPersonRequired, CameraInUse,
    Unreadable, Pending, Interrupted, InvalidChoice, MissingPack, InvalidName,
    Full, NoUndo, PreviewFailed, StoreFailed
};

// Session identity only. The component never dereferences a saved claim.
struct FCreatorClaim {};

namespace Creator
{
inline constexpr int PresetCount=9;
enum class EFrame { FullLength, Shoulders, Face, Boots };
inline constexpr int FrameCount=4;
inline constexpr int BearingCount=24;

// Keep orbit increments in whole inspection stops. Reduce a large or negative
// input before addition and leave an invalid current view untouched.
template<int N>
constexpr bool StepInspection(int& Index,int Steps)
{
    static_assert(N==FrameCount || N==BearingCount);
    if (Index<0 || Index>=N) return false;
    Index=(Index+Steps%N+N)%N;
    return true;
}

constexpr bool ValidOption(int Slot,int Item)
{
    return Slot>=0 && Slot<Count && Item>=0 && Item<Available[Slot];
}

constexpr bool Removes(ESlot Slot,int Item)
{
    return (Slot==Mantle && Item==1) || ((Slot==Hat || Slot==TrailPack) && Item==0);
}

constexpr bool HasSwatch(ESlot Slot,int Item)
{
    return ValidOption(Slot,Item) && !Removes(Slot,Item) &&
        (Slot==Skin || Slot==Eyes || Slot==Hair || Slot==Coat || Slot==Footwear || Slot==Mantle || Slot==Hat);
}

// The real target is UIdentityFitting. Keep the transaction independent of its
// UObject lifetime so the same guard, rollback and commit paths run offline.
template<class TBook,class THistory>
class TDraft : public FCreatorClaim
{
    using Result=ECreatorResult;
    TBook Initial{},Book{};
    THistory History;
    bool Open=false;
    bool Previewing=false;

    constexpr void Clear()
    {
        Initial=TBook{};
        Book=TBook{};
        History.Reset();
        Open=Previewing=false;
    }

    constexpr void Remember()
    {
        if (History.Num()>=24) History.RemoveAt(0);
        History.Add(Book);
    }

    template<class TFit>
    constexpr Result Show(TFit& Fit,const TBook& Next)
    {
        if (!Next.Active.Pack()) return Result::InvalidChoice;
        if (Next.Active.Id[TrailPack] && !Fit.HasPackChoice()) return Result::MissingPack;
        if (!Fit.Preview(Next.Active,this)) return Result::PreviewFailed;
        Previewing=true;
        return Result::Ok;
    }

public:
    static constexpr bool Same(const TBook& A,const TBook& B)
    {
        if (A.Active!=B.Active || A.Outfits.Num()!=B.Outfits.Num()) return false;
        for (int I=0; I<A.Outfits.Num(); ++I)
            if (A.Outfits[I].Clothes!=B.Outfits[I].Clothes ||
                A.Outfits[I].Name.Compare(B.Outfits[I].Name)!=0) return false;
        return true;
    }

    constexpr bool Current(const TBook& Stored) const
    {
        return Open && Initial.Player==Stored.Player && Initial.Previous==Stored.Previous && Same(Initial,Stored);
    }

    constexpr bool IsOpen() const { return Open; }
    constexpr bool HasPreview() const { return Previewing; }
    constexpr Result UndoStatus(bool PackAvailable,bool FormsAvailable=true) const
    {
        if (!Open) return Result::Closed;
        if (History.Num()==0) return Result::NoUndo;
        const auto& Previous=History.Last().Active;
        if (!FormsAvailable && (Previous.Id[Face]>=3 || Previous.Id[Cut]>=3)) return Result::Unavailable;
        return Previous.Id[TrailPack] && !PackAvailable ? Result::MissingPack : Result::Ok;
    }
    constexpr const TBook& Read() const { return Book; }

    template<class TFit>
    constexpr Result Begin(TFit& Fit,bool AllowSavedPreview=true)
    {
        if (Open) return Result::Busy;
        if (!Fit.Writable() || !Fit.Profile().Active.Pack()) return Result::Unreadable;
        const auto State=Fit.FitStatus();
        if (State==FGuestFit::EState::Applying) return Result::Pending;
        Initial=Fit.Profile();
        Book=Initial;
        Open=true;
        // Preserve an unavailable pack in the draft. The player can remove it
        // explicitly or discard without silently rewriting the saved outfit.
        if (AllowSavedPreview && State==FGuestFit::EState::SavedOnly && (!Book.Active.Id[TrailPack] || Fit.HasPackChoice()))
        {
            const Result Outcome=Show(Fit,Book);
            if (Outcome!=Result::Ok) Clear();
            return Outcome;
        }
        return Result::Ok;
    }

    template<class TFit>
    constexpr Result Change(TFit& Fit,const TBook& Next)
    {
        if (!Open) return Result::Closed;
        if (Next.Active!=Book.Active || !Previewing)
        {
            const Result Outcome=Show(Fit,Next);
            if (Outcome!=Result::Ok) return Outcome;
        }
        if (Same(Book,Next)) return Result::Ok;
        Remember();
        Book=Next;
        return Result::Ok;
    }

    template<class TFit>
    constexpr Result Select(TFit& Fit,int Slot,int Item)
    {
        if (!ValidOption(Slot,Item)) return Result::InvalidChoice;
        auto Next=Book;
        Next.Active.Id[Slot]=static_cast<std::uint8_t>(Item);
        return Change(Fit,Next);
    }

    template<class TFit>
    constexpr Result Preset(TFit& Fit,int Index)
    {
        if (Index<0 || Index>=PresetCount) return Result::InvalidChoice;
        auto Next=Book;
        using Look=decltype(Next.Active);
        Next.Active=Look::Preset(Index);
        Next.Active.Dress(Book.Active);
        return Change(Fit,Next);
    }

    template<class TFit>
    constexpr Result TryOn(TFit& Fit,int Index)
    {
        if (!Book.Outfits.IsValidIndex(Index)) return Result::InvalidChoice;
        auto Next=Book;
        Next.Active.Dress(Book.Outfits[Index].Clothes);
        return Change(Fit,Next);
    }

    template<class TFit>
    constexpr Result Undo(TFit& Fit)
    {
        const Result Status=UndoStatus(Fit.HasPackChoice());
        if (Status!=Result::Ok) return Status;
        const Result Outcome=Show(Fit,History.Last());
        if (Outcome==Result::Ok) Book=History.Pop();
        return Outcome;
    }

    template<class TFit>
    constexpr Result Apply(TFit& Fit)
    {
        if (!Open) return Result::Closed;
        if (!Current(Fit.Profile())) return Result::Interrupted;
        if (Fit.FitStatus()==FGuestFit::EState::Applying) return Result::Pending;
        const Result Outcome=Show(Fit,Book);
        if (Outcome!=Result::Ok) return Outcome;
        if (!Fit.Commit(Book,this)) return Result::StoreFailed;
        Clear(); // Do not revert a successful preview while guest replication is in flight.
        return Result::Stored;
    }

    template<class TFit>
    constexpr void Discard(TFit* Fit)
    {
        if (Previewing && Fit) Fit->Revert(this);
        Clear();
    }
};
}
}
