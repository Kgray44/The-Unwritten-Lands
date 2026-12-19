// MSVC: cl /nologo /std:c++20 /Zs /W4 /WX /DIW_CHECK_CREATOR CheckCreator.cpp
// C++20 constant evaluation only. No executable, profile, engine or RPC.
#if defined(IW_CHECK_CREATOR)
#include "../CreatorDraft.h"

namespace
{
using namespace Identity;
using R=ECreatorResult;
using Status=FGuestFit::EState;

template<class T,int Capacity>
struct TList
{
    T Items[Capacity]{};
    int N=0;
    constexpr bool operator==(const TList&) const=default;
    constexpr int Num() const { return N; }
    constexpr bool IsValidIndex(int I) const { return I>=0 && I<N; }
    constexpr const T& operator[](int I) const { return Items[I]; }
    constexpr void Add(const T& Item) { Items[N++]=Item; }
    constexpr const T& Last() const { return Items[N-1]; }
    constexpr T Pop() { return Items[--N]; }
    constexpr void RemoveAt(int I)
    {
        for (; I+1<N; ++I) Items[I]=Items[I+1];
        --N;
    }
    constexpr void Reset() { N=0; }
};

struct Look
{
    V1::FIds Id{};
    constexpr bool operator==(const Look&) const=default;
    constexpr auto Pack() const { return V1::Pack(Id); }
    constexpr void Dress(const Look& Other)
    {
        for (auto Slot:{Coat,Footwear,Mantle,Hat,TrailPack}) Id[Slot]=Other.Id[Slot];
    }
    static constexpr Look Preset(int Index)
    {
        Look L;
        L.Id[Skin]=static_cast<std::uint8_t>(Index);
        return L;
    }
};

struct Label
{
    int Value=0;
    constexpr bool operator==(const Label&) const=default;
    constexpr int Compare(Label Other) const { return Value-Other.Value; }
};

struct Outfit
{
    Label Name;
    Look Clothes;
    constexpr bool operator==(const Outfit&) const=default;
};

struct Book
{
    int Player=17;
    Look Active,Previous;
    TList<Outfit,6> Outfits;
    constexpr bool operator==(const Book&) const=default;
};

struct Target
{
    const FCreatorClaim* Active=nullptr;
    Book Local;
    Look Visible;
    Status State=Status::Current;
    bool Readable=true,Pack=true,CanFit=true,CanStore=true;
    int Previews=0,Rollbacks=0,Submissions=0;

    constexpr Target()
    {
        Local.Active.Id[Hair]=4;
        Local.Previous.Id[Brows]=2;
        Look Saved;
        Saved.Id[Hat]=1;
        Local.Outfits.Add({{1},Saved});
        Visible=Local.Active;
    }

    constexpr const Book& Profile() const { return Local; }
    constexpr bool Writable() const { return Readable; }
    constexpr Status FitStatus() const { return State; }
    constexpr bool HasPackChoice() const { return Pack; }
    constexpr bool Preview(const Look& L,const FCreatorClaim* Claim=nullptr)
    {
        if (Claim!=Active) return false;
        ++Previews;
        if (!CanFit) return false;
        Visible=L;
        return true;
    }
    constexpr void Revert(const FCreatorClaim* Claim=nullptr)
    {
        if (Claim!=Active) return;
        ++Rollbacks;
        Visible=Local.Active;
    }
    constexpr bool Commit(const Book& Next,const FCreatorClaim* Claim=nullptr)
    {
        if (Claim!=Active) return false;
        if (!CanStore || Visible!=Next.Active) return false;
        ++Submissions;
        Local=Next;
        return true;
    }
};

using Draft=Creator::TDraft<Book,TList<Book,24>>;

constexpr bool RejectInvalid()
{
    Target T;
    const auto Original=T.Local;
    Draft D{};
    T.Active=&D;
    T.Readable=false;
    if (D.Begin(T)!=R::Unreadable) return false;
    T.Readable=true;
    T.State=Status::Applying;
    if (D.Begin(T)!=R::Pending) return false;
    T.State=Status::Current;
    if (D.Begin(T)!=R::Ok || D.Begin(T)!=R::Busy || D.Undo(T)!=R::NoUndo) return false;
    for (int Id:{-1,int(Count),256,65536})
        if (D.Select(T,Id,0)!=R::InvalidChoice || D.Preset(T,Id)!=R::InvalidChoice ||
            D.TryOn(T,Id)!=R::InvalidChoice) return false;
    if (D.Preset(T,Creator::PresetCount)!=R::InvalidChoice || D.TryOn(T,1)!=R::InvalidChoice) return false;
    for (int Slot=0; Slot<Count; ++Slot)
        for (int Item:{-1,int(Available[Slot]),255,256,65536})
            if (D.Select(T,Slot,Item)!=R::InvalidChoice) return false;
    T.Pack=false;
    if (D.Select(T,TrailPack,1)!=R::MissingPack || T.Previews) return false;
    T.CanFit=false;
    if (D.TryOn(T,0)!=R::PreviewFailed || D.Apply(T)!=R::PreviewFailed) return false;
    return D.Read()==Original && D.UndoStatus(T.Pack)!=R::Ok && !T.Submissions && T.Local==Original && T.Visible==Original.Active;
}

constexpr bool AbortAndReopen()
{
    Target T;
    Draft D{};
    T.Active=&D;
    const auto Original=T.Local;
    if (D.Begin(T)!=R::Ok || T.Previews || D.TryOn(T,0)!=R::Ok ||
        T.Visible.Id[Hair]!=4 || T.Visible.Id[Hat]!=1 || D.Preset(T,3)!=R::Ok ||
        T.Visible.Id[Skin]!=3 || T.Visible.Id[Hat]!=1) return false;
    FCreatorClaim Other;
    T.Revert();
    if (T.Rollbacks || T.Preview({},&Other) || T.Commit(Original) || T.Visible!=D.Read().Active) return false;
    auto Renamed=D.Read();
    Renamed.Outfits.Items[0].Name.Value=2;
    if (D.Change(T,Renamed)!=R::Ok || D.Read()!=Renamed || T.Local!=Original) return false;
    if (D.Undo(T)!=R::Ok || D.Read().Outfits[0].Name.Value!=1) return false;
    if (D.Select(T,Mantle,1)!=R::Ok || D.Select(T,Hat,0)!=R::Ok) return false;
    D.Discard(&T);
    D.Discard(&T);
    if (T.Submissions || T.Rollbacks!=1 || T.Visible!=Original.Active || T.Local!=Original ||
        D.IsOpen() || D.HasPreview() || D.UndoStatus(T.Pack)==R::Ok || D.Apply(T)!=R::Closed) return false;
    if (D.Begin(T)!=R::Ok || D.Read()!=Original || D.UndoStatus(T.Pack)==R::Ok) return false;
    if (D.Select(T,TrailPack,1)!=R::Ok) return false;
    T.CanStore=false;
    if (D.Apply(T)!=R::StoreFailed || !D.IsOpen() || D.Read().Active!=T.Visible) return false;
    D.Discard(&T);
    return T.Rollbacks==2 && T.Local==Original && !T.Submissions &&
        D.Begin(T)==R::Ok && D.Read()==Original && !D.HasPreview();
}

constexpr bool ConfirmAndRecover()
{
    Target T;
    Draft D{};
    T.Active=&D;
    T.Local.Active.Id[TrailPack]=1;
    T.Pack=false;
    T.State=Status::SavedOnly;
    if (D.Begin(T)!=R::Ok || D.HasPreview() || D.Apply(T)!=R::MissingPack ||
        D.Select(T,TrailPack,0)!=R::Ok || D.UndoStatus(T.Pack)!=R::MissingPack ||
        D.Undo(T)!=R::MissingPack || D.UndoStatus(true)!=R::Ok) return false;
    T.State=Status::Applying;
    if (D.Apply(T)!=R::Pending || T.Submissions) return false;
    T.State=Status::SavedOnly;
    if (D.Apply(T)!=R::Stored || D.Apply(T)!=R::Closed || T.Submissions!=1 || T.Local.Active.Id[TrailPack]) return false;
    D.Discard(&T);
    if (T.Rollbacks || D.Begin(T)!=R::Ok || !D.HasPreview()) return false;
    T.Local.Outfits.Items[0].Name.Value=5;
    if (D.Current(T.Local) || D.Apply(T)!=R::Interrupted) return false;
    D.Discard(&T);
    if (D.Begin(T)!=R::Ok || D.Read()!=T.Local) return false;
    ++T.Local.Player;
    if (D.Apply(T)!=R::Interrupted) return false;
    D.Discard(static_cast<Target*>(nullptr)); // detachment must not roll back a new owner
    return T.Submissions==1 && T.Rollbacks==1 && !D.IsOpen();
}

constexpr bool AllOptions()
{
    Target T;
    Draft D{};
    T.Active=&D;
    if (D.Begin(T)!=R::Ok) return false;
    for (int Slot=0; Slot<Count; ++Slot)
        for (int Item=0; Item<Available[Slot]; ++Item)
            if (D.Select(T,Slot,Item)!=R::Ok || T.Visible.Id[Slot]!=Item || !T.Visible.Pack()) return false;
    for (int I=0; I<24; ++I) if (D.Undo(T)!=R::Ok) return false;
    return D.UndoStatus(T.Pack)!=R::Ok && D.Undo(T)==R::NoUndo && !T.Submissions;
}

constexpr bool Inspection()
{
    using namespace Identity::Creator;
    int Bearing=0, Frame=0;
    if (!StepInspection<BearingCount>(Bearing,-1) || Bearing!=23 ||
        !StepInspection<BearingCount>(Bearing,25) || Bearing!=0) return false;
    if (!StepInspection<FrameCount>(Frame,-1) || Frame!=3 ||
        !StepInspection<FrameCount>(Frame,1) || Frame!=0) return false;
    if (!StepInspection<BearingCount>(Bearing,2147483647) || Bearing!=7 ||
        !StepInspection<BearingCount>(Bearing,-2147483647-1) || Bearing!=23) return false;
    Frame=4;
    Bearing=-1;
    return !StepInspection<FrameCount>(Frame,-1) && Frame==4 &&
        !StepInspection<BearingCount>(Bearing,1) && Bearing==-1;
}

constexpr bool MissingSculpt()
{
    Target T;
    Draft D{};
    T.Active=&D;
    T.State=Status::SavedOnly;
    T.Local.Active.Id[Face]=4;
    T.Local.Active.Id[Cut]=3;
    const auto Original=T.Local;
    if (D.Begin(T,false)!=R::Ok || D.HasPreview() || T.Previews || D.Read()!=Original) return false;
    if (D.Preset(T,0)!=R::Ok || D.UndoStatus(true,false)!=R::Unavailable ||
        D.UndoStatus(true,true)!=R::Ok) return false;
    D.Discard(&T);
    return T.Local==Original && !T.Submissions;
}

static_assert(MissingSculpt());
static_assert(Inspection());
static_assert(RejectInvalid());
static_assert(AbortAndReopen());
static_assert(ConfirmAndRecover());
static_assert(AllOptions());
static_assert(Creator::HasSwatch(Hat,1) && Creator::HasSwatch(Skin,0) && !Creator::HasSwatch(Brows,1));
static_assert(Creator::Removes(Hat,0) && Creator::Removes(TrailPack,0) && Creator::Removes(Mantle,1));
static_assert(!Creator::HasSwatch(Mantle,1) && !Creator::HasSwatch(Hat,0) && !Creator::HasSwatch(TrailPack,1));
}
#endif
