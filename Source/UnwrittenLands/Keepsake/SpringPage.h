#pragma once

#include "ObjectHistory.h"
#include "../Quartermaster/InstalledMembers.h"

namespace Keepsake
{
// The book is one Quartermaster assembly. The press is a dedicated slot,
// each leaf has its own stable slot. The order of the leaves is private.
struct Binding
{
    Id World{}, Owner{}, Album{}, Press{};
    bool operator==(const Binding&) const = default;
};

enum class Season : std::uint8_t { Spring, Summer, Autumn, Winter };
struct FirstVisit
{
    Id Place{}, Visit{}, Year{}, Day{}, Tick{};
    Season When{};
    bool operator==(const FirstVisit&) const = default;
};

// Supplied by the gathering and discovery owners at admission, never inferred
// from scenery, current position, real time, or the species of a nearby item.
struct Flower
{
    Binding Book{};
    QM::ItemRef Root{};
    Id Natural{}, Material{}, Variation{};
    FirstVisit First{};
    bool operator==(const Flower&) const = default;
};

enum class Stage : std::uint8_t { Loose, Pressing, Paused, Mounted };
enum class Action : std::uint8_t { Start, Interrupt, Resume, Cancel, Mount, Move };

struct Request
{
    Id Operation{}, Revision{}, Actor{}, Album{}, Item{}, Target{};
    Action Kind{};
    bool operator==(const Request&) const = default;
};

// No inventory, photo, profile grants or second clock in this record.
// Continuum admits this reference alongside the actual owner snapshots.
struct Memory
{
    Flower Origin{};
    Id Revision{1}, Job{}, Tick{}, ReadyAt{};
    Stage State{};
    Request Last{};
    QM::ItemRef Current{}; // also pins this installation across cancel and re-press
    bool operator==(const Memory&) const = default;
};

struct Custody
{
    const QM::MemberStack& Loose;
    const QM::InstalledSet& Book;
    std::span<const QM::ItemHistory> History;
    std::span<const Id> Pages;
};

inline bool Leaf(const Custody& View, Id Slot, Id Press)
{
    return Slot && Slot != Press && std::count(View.Pages.begin(), View.Pages.end(), Slot) == 1;
}

struct Located
{
    const QM::ItemHistory* Event{};
    Id Slot{};
};

// Join against the admitted gather receipt again on return. A missing record,
// a fork, a second holder or a broken page is never a reason to respawn it.
inline Located Locate(const Memory& M, const Flower& Gather, const Custody& View)
{
    const auto& B = Gather.Book;
    const auto& F = Gather.First;
    const auto& S = View.Loose;
    const auto& A = View.Book;
    if (M.Origin != Gather || !B.World || !B.Owner || !B.Press || !B.Album ||
        !F.Year || !F.Day || !F.Visit || F.When > Season::Winter || !Gather.Variation ||
        !QM::ValidRef(Gather.Root) || !M.Revision || M.Tick < F.Tick || M.State > Stage::Mounted ||
        S.World != B.World || A.World != B.World || A.Assembly != B.Album || S.Id == B.Album ||
        S.Material != Gather.Material || !QM::ValidMemberStack(S) || !QM::ValidInstalledSet(A) ||
        View.History.size() > 4096 || View.Pages.size() > QM::MaxInstalledMembers ||
        std::find(View.Pages.begin(),View.Pages.end(),B.Press) != View.Pages.end()) return {};

    QM::ItemRef Ref{};
    Id Slot = 0;
    for (std::size_t I = 0; I < S.Count; ++I)
        if (S.Members[I].Ref.Item == Gather.Root.Item) Ref = S.Members[I].Ref;
    for (std::size_t I = 0; I < A.Count; ++I)
    {
        const auto& Member = A.Members[I];
        if (Member.Ref.Item != Gather.Root.Item) continue;
        if (Ref.Item || Member.Material != Gather.Material) return {};
        Ref = Member.Ref;
        Slot = Member.Slot;
    }
    if (!Ref.Item || Ref != M.Current || (M.State == Stage::Loose ? Slot != 0 || M.Job || M.ReadyAt :
        M.State == Stage::Mounted ? !Leaf(View,Slot,B.Press) || !M.Job || M.ReadyAt :
        Slot != B.Press || !M.Job || !M.ReadyAt)) return {};
    const auto& L = M.Last;
    if (M.Revision == 1)
    {
        if (L != Request{} || M.State != Stage::Loose || Ref != Gather.Root || M.Tick != F.Tick) return {};
    }
    else if (!L.Operation || L.Revision != M.Revision - 1 || L.Actor != B.Owner ||
        L.Item != Ref.Item || L.Album != B.Album || L.Kind > Action::Move ||
        (M.State == Stage::Mounted ? L.Target != Slot || (L.Kind != Action::Mount && L.Kind != Action::Move) :
         L.Target || (M.State == Stage::Paused ? L.Kind != Action::Interrupt :
         M.State == Stage::Loose ? L.Kind != Action::Cancel :
         L.Kind != Action::Start && L.Kind != Action::Resume))) return {};

    const QM::ItemHistory* Current = nullptr;
    std::size_t Events = 0;
    for (const auto& H : View.History)
    {
        if (H.World != B.World || H.Item != Ref.Item) continue;
        if (H.History == Ref.History) Current = &H;
        ++Events;
    }
    if (!Current || Events > QM::MaxHistoryTrace) return {};
    const auto Path = QM::TraceHistory(*Current, View.History, true);
    if (Path.Status != QM::HistoryStatus::Complete || Path.Events.size() != Events) return {};
    const auto& Root = Path.Events.front();
    if (Root.Kind != QM::HistoryKind::Gathered || Root.History != Gather.Root.History ||
        Root.NaturalSource != Gather.Natural || Root.Place != F.Place || Root.Actor != B.Owner) return {};
    for (std::size_t I = 0; I < Events; ++I)
    {
        const auto& H = Path.Events[I];
        if (H.Item != Ref.Item || H.Material != Gather.Material || (I &&
            (H.Context != B.Album || H.Kind != (I % 2 ? QM::HistoryKind::Installed : QM::HistoryKind::Removed))))
            return {};
    }
    if (bool(Slot) != (Events % 2 == 0)) return {};
    return {Current,Slot};
}

// One trusted Artisan decision bound to the exact action and prior job.
// Only Artisan decides how much drying survived, and when it is ready.
struct PressResult
{
    Request For{};
    Id World{}, Job{}, Tick{}, ReadyAt{};
    bool Admitted{}, Finished{};
};

struct Admission
{
    QM::InstallationAccess Access{};
    Id Place{}, FirstHistory{}, Sequence{};
    PressResult Work{};
};

struct Proposal
{
    QM::MemberStack Loose{};
    QM::InstalledSet Book{};
    std::array<QM::ItemHistory,2> Events{};
    std::size_t Count{};
    Memory Next{};
};

enum class Result { Ready, Replay, Denied, Conflict, Invalid, NotReady, NoSpace, Interrupted };

// Call under the existing host transaction. Never expose the intermediate
// stack between RemoveMember and InstallMember, even for a page-to-page move.
// Publish compares ALL input revisions, commits the Artisan result, history,
// assembly, loose stock and memory together, or leaves them all untouched.
template<class Publish>
Result Propose(const Memory& M, const Flower& Gather, const Custody& View,
               const Request& R, const Admission& Host, Publish&& Commit)
{
    const auto& B = Gather.Book;
    const auto& A = Host.Access;
    if (!A.Authorized || !A.Local || !A.Compatible || !R.Operation || R.Actor != B.Owner ||
        R.Album != B.Album || R.Item != Gather.Root.Item) return Result::Denied;
    const auto Here = Locate(M,Gather,View);
    if (!Here.Event) return Result::Invalid;
    if (R.Operation == M.Last.Operation) return R == M.Last ? Result::Replay : Result::Conflict;
    if (R.Revision != M.Revision || M.Revision == UINT64_MAX || !A.HistoryFresh) return Result::Conflict;
    const auto& W = Host.Work;
    if (!W.Admitted || W.World != B.World || W.For != R || W.Tick < M.Tick ||
        !W.Job || (M.Job && M.Job != W.Job) || !Host.Place) return Result::Denied;
    const bool ToPage = R.Kind == Action::Mount || R.Kind == Action::Move;
    if (ToPage ? !Leaf(View,R.Target,B.Press) || Here.Slot == R.Target : R.Target != 0)
        return Result::Invalid;

    Stage Next;
    switch (R.Kind)
    {
    case Action::Start:
        if (M.State != Stage::Loose) return Result::Invalid;
        Next = Stage::Pressing;
        break;
    case Action::Interrupt:
        if (M.State != Stage::Pressing) return Result::Invalid;
        Next = Stage::Paused;
        break;
    case Action::Resume:
        if (M.State != Stage::Paused) return Result::Invalid;
        Next = Stage::Pressing;
        break;
    case Action::Cancel:
        if (M.State != Stage::Paused && M.State != Stage::Pressing) return Result::Invalid;
        Next = Stage::Loose;
        break;
    case Action::Mount:
        if (M.State != Stage::Pressing || !W.Finished || W.Tick < M.ReadyAt) return Result::NotReady;
        Next = Stage::Mounted;
        break;
    case Action::Move:
        if (M.State != Stage::Mounted) return Result::Invalid;
        Next = Stage::Mounted;
        break;
    default: return Result::Invalid;
    }
    if ((Next == Stage::Pressing || Next == Stage::Paused) && (!W.ReadyAt || W.Finished))
        return Result::Invalid;

    Proposal P{View.Loose,View.Book};
    P.Next = {Gather,M.Revision+1,Next == Stage::Loose ? 0 : W.Job,W.Tick,
              Next == Stage::Pressing || Next == Stage::Paused ? W.ReadyAt : 0,Next,R};
    const auto Order = [&](Id Slot)
    {
        return QM::InstallationOrder{B.World,B.Album,P.Book.Revision,P.Loose.Revision,Slot,
            Host.FirstHistory + P.Count,Host.Sequence + P.Count,Host.Place,R.Actor};
    };
    auto Prior = *Here.Event;
    P.Next.Current = M.Current;
    if (ToPage || R.Kind == Action::Cancel)
    {
        // RemoveMember requires a free staging position, even for an
        // intra-book transfer. Do not invent a phantom overflow container.
        if (P.Loose.Count == QM::MaxStackMembers) return Result::NoSpace;
        const auto Removed = QM::RemoveMember(P.Loose,P.Book,Prior,Order(Here.Slot),A);
        if (Removed.Status != QM::PackResult::Ready) return Result::Conflict;
        P.Book = Removed.Assembly;
        P.Loose = Removed.Stack;
        P.Events[P.Count++] = Prior = Removed.Event;
    }
    if (ToPage || R.Kind == Action::Start)
    {
        const auto Pick = QM::PickMembers(P.Loose,std::array<Id,1>{R.Item},A.Authorized);
        const auto Added = QM::InstallMember(P.Loose,P.Book,Pick,Prior,Order(ToPage ? R.Target : B.Press),A);
        if (Added.Status != QM::PackResult::Ready) return Result::Conflict;
        P.Book = Added.Assembly;
        P.Loose = Added.Stack;
        P.Events[P.Count++] = Added.Event;
    }
    if (P.Count)
    {
        P.Next.Current = {R.Item,P.Events[P.Count-1].History};
        std::vector<QM::ItemHistory> Chain(View.History.begin(),View.History.end());
        Chain.insert(Chain.end(),P.Events.begin(),P.Events.begin()+P.Count);
        if (!Locate(P.Next,Gather,{P.Loose,P.Book,Chain,View.Pages}).Event) return Result::Invalid;
    }
    return Commit(P) ? Result::Ready : Result::Interrupted;
}
}
