#pragma once
#include "IndividualHistory.h"
#include "FirstDelivery.h"
#include "MaterialClaims.h"
#include <cmath>
#include <optional>

namespace Quartermaster
{
// Wayfinder keeps this key across rebuilds. Moving a member never changes the
// identity of its siblings or creates a new card for a different condition.
struct FieldGroup
{
    std::uint64_t World=0,Stack=0,Material=0;
    bool operator==(const FieldGroup&) const = default;
};
inline FieldGroup GroupOf(const MemberStack& S) { return {S.World,S.Id,S.Material}; }

// For ordinary stock apply the current claims to a read-only projection,
// including when rechecking a pending pick. Never persist this overlay.
inline MemberStack FieldAvailability(const MemberStack& Stock,const MaterialClaims& Claims)
{
    if (!ValidMemberStack(Stock) || !ValidClaims(Claims) || Stock.World!=Claims.World) return {};
    auto View=Stock;
    for (const auto& C : Claims.Entries)
    {
        if (!C.Id) continue;
        for (std::size_t I=0; I<View.Count; ++I)
            if (View.Members[I].Ref.Item==C.Piece)
            {
                if (C.Status==ClaimStatus::Consumed) return {};
                View.Members[I].Reserved=true;
            }
    }
    return View;
}

enum class FieldRestriction { None,OtherOwner,Unsuitable };
struct FieldRow
{
    StackMember Member{};
    HistoryFacts Facts{};
    std::uint64_t Origin=0,Tree=0;
    std::optional<double> GrainDegrees; // owner measurement only
    FieldRestriction Restriction=FieldRestriction::None;
    bool Eligible() const { return Restriction==FieldRestriction::None && !Member.Reserved && !Member.Protected; }
};

struct FieldCard
{
    FieldGroup Group{};
    std::uint64_t Revision=0;
    MemberSummary Summary{};
    std::vector<FieldRow> Rows;
    std::size_t Restricted=0;
};

// Receive only the permitted history window and the owner's optional grain
// lookup. Do not estimate grain from moisture, IDs or the current sort order.
template<class Survey>
FieldCard InspectFieldStack(const MemberStack& S,std::span<const ItemHistory> Events,
                            bool Visible,Survey ReadGrain)
{
    const auto Summary=SummarizeMembers(S,Visible);
    if (!Summary.Valid || Events.size()>4096) return {};
    FieldCard Card{GroupOf(S),S.Revision,Summary,{}};
    Card.Rows.reserve(S.Count);
    std::vector<const ItemHistory*> Index;
    Index.reserve(Events.size());
    for (const auto& E : Events)
    {
        if (E.World!=S.World || !ValidItemHistory(E)) return {};
        Index.push_back(&E);
    }
    std::sort(Index.begin(),Index.end(),[](auto A,auto B){return A->History<B->History;});
    for (std::size_t I=1; I<Index.size(); ++I)
        if (Index[I-1]->History==Index[I]->History) return {};
    // A complete post-commit archive can expose an old loose-stock image.
    // Never offer a parent that was already consumed, moved or installed.
    for (const auto& E : Events)
        for (std::size_t J=0; J<E.Count; ++J)
        {
            const auto Ref=E.Parents[J];
            const auto End=S.Members.begin()+S.Count;
            const auto It=std::lower_bound(S.Members.begin(),End,Ref.Item,
                [](const auto& M,auto Id){return M.Ref.Item<Id;});
            if (It!=End && It->Ref==Ref) return {};
        }
    const auto Find=[&](ItemRef Ref)->const ItemHistory* {
        const auto It=std::lower_bound(Index.begin(),Index.end(),Ref.History,
            [](auto E,auto Id){return E->History<Id;});
        return It!=Index.end() && (*It)->History==Ref.History && (*It)->Item==Ref.Item ? *It : nullptr;
    };
    for (std::size_t I=0; I<S.Count; ++I)
    {
        const auto& M=S.Members[I];
        auto E=Find(M.Ref);
        if (!E || E->Material!=S.Material || E->Kind==HistoryKind::Installed) return {};
        FieldRow Row{M,E->Facts,0,0,ReadGrain(M.Ref)};
        if (Row.GrainDegrees && (!std::isfinite(*Row.GrainDegrees) ||
            *Row.GrainDegrees<0 || *Row.GrainDegrees>90)) return {};
        // Handoffs record a place, not a new tree. Walk the same specimen
        // back to gathering (or its crafting station for a made object).
        while (E->Kind!=HistoryKind::Gathered && E->Kind!=HistoryKind::Crafted)
        {
            const auto* Parent=Find(E->Parents[0]);
            if (!Parent || Parent->Sequence>=E->Sequence || Parent->Material!=E->Material) return {};
            E=Parent;
        }
        Row.Origin=E->Place;
        Row.Tree=E->NaturalSource;
        Card.Rows.push_back(Row);
    }
    return Card;
}
inline FieldCard InspectFieldStack(const MemberStack& S,std::span<const ItemHistory> Events,bool Visible)
{
    return InspectFieldStack(S,Events,Visible,[](ItemRef){return std::nullopt;});
}

// Read-only receipt. It has no authority to create a basket or return its
// parents to the stack. No extra save record is needed after a cold return.
struct WeaveNote
{
    ItemRef Basket{},Frame{};
    std::uint64_t Tree=0,Place=0,Source=0,Bench=0;
    std::array<ItemRef,2> Fibers{};
    // Derived at the accepted event, never from today's stack count.
    HistoryFacts FrameFacts{};
    std::uint64_t FiberStack=0,HarvestPlace=0,Transaction=0,Recipe=0;
    std::array<std::uint64_t,2> Plants{};
    std::size_t LeftAtWeave=0;
    bool Drawn=false;
    bool operator==(const WeaveNote&) const=default;

    // A visible receipt has one distinct output, frame and two strands.
    // The card can outlive the loose members, so use only the owner's
    // replayed references. Never look them up by their current row.
    bool Complete() const
    {
        if (!Tree || !Place || !Bench) return false;
        const std::array Parts{Basket,Frame,Fibers[0],Fibers[1]};
        for (std::size_t I=0;I<Parts.size();++I)
        {
            if (!ValidRef(Parts[I])) return false;
            for (std::size_t J=0;J<I;++J)
                if (Parts[I].Item==Parts[J].Item || Parts[I].History==Parts[J].History) return false;
        }
        return true;
    }
    bool Recorded() const
    {
        return Complete() && FiberStack && HarvestPlace && Plants[0] && Plants[1] &&
            Transaction && Recipe && ValidHistoryFacts(FrameFacts) && LeftAtWeave<MaxStackMembers;
    }
    ItemRef FromSameTree(const FieldCard& Card) const
    {
        if (!Tree || !ValidRef(Frame) || !ValidRef(Basket) || !Card.Summary.Valid ||
            Card.Rows.size()!=Card.Summary.Total) return {};
        for (const auto& Row:Card.Rows)
            if (Row.Eligible() && Row.Tree==Tree && Row.Member.Ref.Item!=Frame.Item)
                return Row.Member.Ref;
        return {};
    }
};

// Local navigation, never input authority. Back folds the same card. A
// removed focus moves to its nearest surviving neighbour without selecting it.
struct FieldCursor
{
    FieldGroup Group{};
    ItemRef Focus{},Selected{};
    std::size_t First=0,Index=0;
    bool Expanded=false;
    ItemRef Pinned{};
    std::uint64_t Revision=0;

    void Refresh(const FieldCard& Card,std::size_t VisibleRows)
    {
        if (Group!=Card.Group) *this=FieldCursor{Card.Group};
        const auto& Rows=Card.Rows;
        if (Rows.empty()) { *this=FieldCursor{Group}; return; }
        if (!Reference(Card)) { Pinned={}; Revision=0; }
        const auto Locate=[&](ItemRef R) {
            return std::find_if(Rows.begin(),Rows.end(),[&](const auto& X){return X.Member.Ref==R;});
        };
        const auto Chosen=Locate(Selected);
        if (Chosen==Rows.end() || !Chosen->Eligible()) Selected={};
        const auto It=Locate(Focus);
        Index=It==Rows.end() ? std::min(Index,Rows.size()-1) : std::size_t(It-Rows.begin());
        Focus=Rows[Index].Member.Ref;
        const auto N=std::clamp(VisibleRows,std::size_t{1},Rows.size());
        First=std::min({First,Index,Rows.size()-N});
        if (Index>=First+N) First=Index+1-N;
    }
    // A temporary comparison stays on this page only. It cannot reserve,
    // favorite or choose anything, even if the viewed page changes.
    const FieldRow* Reference(const FieldCard& Card) const
    {
        if (Card.Group!=Group || !Card.Summary.Valid || Card.Summary.Total!=Card.Rows.size() ||
            !ValidRef(Pinned) || !Revision || Revision!=Card.Revision) return nullptr;
        for (const auto& Row:Card.Rows)
            if (Row.Member.Ref==Pinned && Row.Restriction!=FieldRestriction::OtherOwner) return &Row;
        return nullptr;
    }
    bool ToggleReference(const FieldCard& Card)
    {
        if (!Expanded || Card.Group!=Group || !Card.Summary.Valid || Card.Summary.Total!=Card.Rows.size() ||
            Index>=Card.Rows.size() || Card.Rows[Index].Member.Ref!=Focus ||
            Card.Rows[Index].Restriction==FieldRestriction::OtherOwner || !ValidRef(Focus) || !Card.Revision)
            return false;
        const bool Remove=Pinned==Focus && Reference(Card);
        Pinned=Remove ? ItemRef{} : Focus;
        Revision=Remove ? 0 : Card.Revision;
        return true;
    }
    bool Exchange(const FieldCard& Card)
    {
        if (!Expanded || !Reference(Card) || Pinned==Focus ||
            Index>=Card.Rows.size() || Card.Rows[Index].Member.Ref!=Focus ||
            Card.Rows[Index].Restriction==FieldRestriction::OtherOwner) return false;
        std::swap(Focus,Pinned);
        Refresh(Card,1);
        return true;
    }
    // Opening a receipt never changes the bench pick or substitutes a neighbour.
    bool InspectReceipt(const FieldCard& Card,ItemRef Exact)
    {
        if (Group!=Card.Group || !Card.Summary.Valid || !ValidRef(Exact) ||
            Card.Summary.Total!=Card.Rows.size()) return false;
        const auto It=std::find_if(Card.Rows.begin(),Card.Rows.end(),
            [&](const FieldRow& R){return R.Member.Ref==Exact;});
        if (It==Card.Rows.end() || It->Restriction==FieldRestriction::OtherOwner) return false;
        Focus=Exact;
        Index=First=std::size_t(It-Card.Rows.begin());
        Expanded=true;
        return true;
    }
    void Jump(const FieldCard& Card,int Offset,std::size_t VisibleRows,bool EligibleOnly=false)
    {
        Refresh(Card,VisibleRows);
        if (!Expanded || !Offset || Card.Rows.empty()) return;
        const auto Last=std::int64_t(Card.Rows.size())-1;
        auto Next=std::clamp(std::int64_t(Index)+Offset,std::int64_t(0),Last);
        if (EligibleOnly)
        {
            while (Next>=0 && Next<=Last && !Card.Rows[std::size_t(Next)].Eligible())
                Next+=Offset<0 ? -1 : 1;
            if (Next<0 || Next>Last) return;
        }
        Focus=Card.Rows[std::size_t(Next)].Member.Ref;
        Refresh(Card,VisibleRows);
    }
    void Step(const FieldCard& Card,int Direction,std::size_t VisibleRows)
    {
        Refresh(Card,VisibleRows);
        if (!Expanded || !Direction) return;
        if (Direction<0 && Index) --Index;
        if (Direction>0 && Index+1<Card.Rows.size()) ++Index;
        Focus=Card.Rows[Index].Member.Ref;
        Refresh(Card,VisibleRows);
    }
};

enum class FieldChoice { Quick,Random,Exact };
struct FieldPick
{
    MemberSelection Selection{};
    std::size_t SeenCount=0;
    bool operator==(const FieldPick&) const = default;
};

// Resolve once at the host. Retain this complete answer for a retry. The
// selection captures the exact history as well as the original draw seed.
// Bind every projected row to the exact current owner-supplied stack. A
// malformed or stale card cannot choose a different specimen by row index.
inline bool MatchesFieldCard(const FieldCard& Card,const MemberStack& S)
{
    if (!Card.Summary.Valid || !ValidMemberStack(S) || Card.Group!=GroupOf(S) ||
        Card.Revision!=S.Revision || Card.Summary.Total!=S.Count || Card.Rows.size()!=S.Count) return false;
    for (std::size_t I=0; I<S.Count; ++I)
        if (Card.Rows[I].Member!=S.Members[I] ||
            static_cast<unsigned>(Card.Rows[I].Restriction)>static_cast<unsigned>(FieldRestriction::Unsuitable)) return false;
    return true;
}
inline bool FieldRowEligible(const FieldCard& Card,ItemRef Exact)
{
    for (const auto& Row : Card.Rows)
        if (Row.Member.Ref==Exact) return Row.Eligible();
    return false;
}
inline FieldPick ChooseFieldMember(const FieldCard& Card,const MemberStack& S,bool Allowed,
                                   FieldChoice Mode,ItemRef Exact={},std::uint64_t Seed=0)
{
    if (!Allowed || !MatchesFieldCard(Card,S)) return {};
    MemberSelection Pick;
    if (Mode==FieldChoice::Random) Pick=RandomMembers(S,1,Seed,true);
    else
    {
        if (Mode==FieldChoice::Quick)
        {
            const auto It=std::find_if(Card.Rows.begin(),Card.Rows.end(),[](const auto& Row){return Row.Eligible();});
            if (It==Card.Rows.end()) return {};
            Exact=It->Member.Ref;
        }
        else if (Mode!=FieldChoice::Exact) return {};
        Pick=PickMembers(S,{&Exact.Item,1},true);
        if (Pick.Items[0]!=Exact) return {};
    }
    return Pick.Count==1 && FieldRowEligible(Card,Pick.Items[0]) ? FieldPick{Pick,S.Count} : FieldPick{};
}
inline PackResult CheckFieldPick(const MemberStack& S,const FieldPick& Pick,bool Allowed)
{
    if (!Allowed) return PackResult::Denied;
    if (Pick.SeenCount!=S.Count) return PackResult::Stale;
    if (Pick.Selection.Count!=1) return PackResult::Invalid;
    return ConsumeMembers(S,Pick.Selection,true).Status;
}

// Keep one host-side resolution with a pending operation. A replay never
// issues another write or consumes a new draw. Recheck CheckFieldPick on
// the latest availability projection immediately before Artisan admission.
struct FieldIntent
{
    std::uint64_t Operation=0,Actor=0;
    FieldGroup Group{};
    std::uint64_t Revision=0;
    std::size_t Count=0;
    FieldChoice Choice=FieldChoice::Quick;
    ItemRef Exact{};
    bool operator==(const FieldIntent&) const = default;
};
struct ResolvedFieldPick
{
    FieldIntent Intent{};
    FieldPick Pick{};
    bool operator==(const ResolvedFieldPick&) const = default;
};
inline Result ResolveFieldPick(const FieldIntent& I,const FieldCard& Card,const MemberStack& S,
    std::uint64_t Actor,bool Allowed,std::uint64_t DrawSeed,ResolvedFieldPick& Pending)
{
    if (!Allowed || !Actor || Actor!=I.Actor) return Result::Denied;
    if (!I.Operation || (I.Choice!=FieldChoice::Exact && I.Exact!=ItemRef{})) return Result::Invalid;
    if (Pending.Intent.Operation)
    {
        if (Pending.Intent!=I) return Result::Conflict;
        return MatchesFieldCard(Card,S) && FieldRowEligible(Card,Pending.Pick.Selection.Items[0]) &&
            CheckFieldPick(S,Pending.Pick,true)==PackResult::Ready ? Result::Replay : Result::Stale;
    }
    if (GroupOf(S)!=I.Group || S.Revision!=I.Revision || S.Count!=I.Count) return Result::Stale;
    const auto Pick=ChooseFieldMember(Card,S,true,I.Choice,I.Exact,DrawSeed);
    if (!Pick.Selection.Count) return Result::Blocked;
    Pending={I,Pick};
    return Result::Applied;
}

// A favourite uses the existing protected bit and therefore survives the
// normal member codec. Only the protection owner can explicitly unmark it.
// Never edit fixed practice stock here. Its journal replays recipes only.
inline PackResult SetFieldFavorite(MemberStack& Staged,const FieldCard& Seen,ItemRef Ref,
                                   bool Keep,bool MayEditProtection)
{
    if (!MayEditProtection) return PackResult::Denied;
    if (!Seen.Summary.Valid || GroupOf(Staged)!=Seen.Group || Staged.Revision!=Seen.Revision ||
        Staged.Count!=Seen.Summary.Total) return PackResult::Stale;
    if (!ValidMemberStack(Staged) || Staged.Revision==UINT64_MAX) return PackResult::Invalid;
    if (!MatchesFieldCard(Seen,Staged)) return PackResult::Stale;
    for (std::size_t I=0; I<Staged.Count; ++I)
    {
        auto& M=Staged.Members[I];
        if (M.Ref!=Ref) continue;
        if (M.Reserved || Seen.Rows[I].Restriction==FieldRestriction::OtherOwner) return PackResult::Denied;
        if (M.Protected!=Keep) { M.Protected=Keep; ++Staged.Revision; }
        return PackResult::Ready;
    }
    return PackResult::Stale;
}
}
