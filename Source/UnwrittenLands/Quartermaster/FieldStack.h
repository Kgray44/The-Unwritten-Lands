#pragma once
#include "IndividualHistory.h"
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

struct FieldRow
{
    StackMember Member{};
    HistoryFacts Facts{};
    std::uint64_t Origin=0,Tree=0;
    std::optional<double> GrainDegrees; // owner measurement only
    bool Eligible() const { return !Member.Reserved && !Member.Protected; }
};

struct FieldCard
{
    FieldGroup Group{};
    std::uint64_t Revision=0;
    MemberSummary Summary{};
    std::vector<FieldRow> Rows;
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

// Local navigation, never input authority. Back folds the same card. A
// removed focus moves to its nearest surviving neighbour without selecting it.
struct FieldCursor
{
    FieldGroup Group{};
    ItemRef Focus{},Selected{};
    std::size_t First=0,Index=0;
    bool Expanded=false;

    void Refresh(const FieldCard& Card,std::size_t VisibleRows)
    {
        if (Group!=Card.Group) *this=FieldCursor{Card.Group};
        const auto& Rows=Card.Rows;
        if (Rows.empty()) { *this=FieldCursor{Group}; return; }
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
inline FieldPick ChooseFieldMember(const FieldCard& Card,const MemberStack& S,bool Allowed,
                                   FieldChoice Mode,ItemRef Exact={},std::uint64_t Seed=0)
{
    if (!Allowed || !Card.Summary.Valid || Card.Group!=GroupOf(S) || Card.Revision!=S.Revision ||
        Card.Summary.Total!=S.Count || !ValidMemberStack(S)) return {};
    MemberSelection Pick;
    if (Mode==FieldChoice::Random) Pick=RandomMembers(S,1,Seed,true);
    else
    {
        if (Mode==FieldChoice::Quick)
        {
            const auto End=S.Members.begin()+S.Count;
            const auto It=std::find_if(S.Members.begin(),End,[](const auto& M){return !M.Protected && !M.Reserved;});
            if (It==End) return {};
            Exact=It->Ref;
        }
        else if (Mode!=FieldChoice::Exact) return {};
        Pick=PickMembers(S,{&Exact.Item,1},true);
        if (Pick.Items[0]!=Exact) return {};
    }
    return Pick.Count==1 ? FieldPick{Pick,S.Count} : FieldPick{};
}
inline PackResult CheckFieldPick(const MemberStack& S,const FieldPick& Pick,bool Allowed)
{
    if (!Allowed) return PackResult::Denied;
    if (Pick.SeenCount!=S.Count) return PackResult::Stale;
    if (Pick.Selection.Count!=1) return PackResult::Invalid;
    return ConsumeMembers(S,Pick.Selection,true).Status;
}

// A favourite uses the existing protected bit and therefore survives the
// normal member codec. Only the protection owner can explicitly unmark it.
inline PackResult SetFieldFavorite(MemberStack& Staged,const FieldCard& Seen,ItemRef Ref,
                                   bool Keep,bool MayEditProtection)
{
    if (!MayEditProtection) return PackResult::Denied;
    if (!Seen.Summary.Valid || GroupOf(Staged)!=Seen.Group || Staged.Revision!=Seen.Revision ||
        Staged.Count!=Seen.Summary.Total) return PackResult::Stale;
    if (!ValidMemberStack(Staged) || Staged.Revision==UINT64_MAX) return PackResult::Invalid;
    for (std::size_t I=0; I<Staged.Count; ++I)
    {
        auto& M=Staged.Members[I];
        if (M.Ref!=Ref) continue;
        if (M.Reserved) return PackResult::Denied;
        if (M.Protected!=Keep) { M.Protected=Keep; ++Staged.Revision; }
        return PackResult::Ready;
    }
    return PackResult::Stale;
}
}
