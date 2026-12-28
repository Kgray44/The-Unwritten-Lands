#pragma once
#include "FieldStack.h"

namespace Quartermaster
{
// Read-only. A weave identifies a spent frame. This view follows its
// recorded origin to loose material now, including later pickups. It never
// infers which current twigs were on hand when the basket was made.
enum class BasketLink { Tree,Place };
// A value-only view over the existing published receipt and card. No UI
// command, work order, actor, physical access token or new receipt format.
struct BasketReading
{
    FieldCard Card{};
    WeaveNote Note{};
    ItemRef Selected{};
};
inline bool ValidBasketReading(const BasketReading& Seen)
{
    const auto& Note=Seen.Note;
    const auto& Card=Seen.Card;
    if (!Note.Recorded() || !Note.Source || !(Note.FrameFacts.Known&KnownLength) ||
        !Card.Summary.Valid || Card.Summary.Total!=Card.Rows.size() || Card.Rows.size()>MaxStackMembers ||
        (Seen.Selected!=ItemRef{} && !ValidRef(Seen.Selected))) return false;
    MemberStack View{Card.Group.World,Card.Group.Stack,Card.Revision,Card.Group.Material,Card.Rows.size()};
    std::size_t Restricted=0;
    bool SelectedFound=Seen.Selected==ItemRef{};
    for (std::size_t I=0;I<Card.Rows.size();++I)
    {
        const auto& Row=Card.Rows[I];
        const auto Ref=Row.Member.Ref;
        if (static_cast<unsigned>(Row.Restriction)>static_cast<unsigned>(FieldRestriction::Unsuitable) ||
            !ValidHistoryFacts(Row.Facts) ||
            (Row.GrainDegrees && (!std::isfinite(*Row.GrainDegrees) || *Row.GrainDegrees<0. || *Row.GrainDegrees>90.))) return false;
        for (const auto Used:{Note.Basket,Note.Frame,Note.Fibers[0],Note.Fibers[1]})
            if (Ref.Item==Used.Item || Ref.History==Used.History) return false;
        View.Members[I]=Row.Member;
        if (!Row.Member.Reserved && !Row.Member.Protected && Row.Restriction!=FieldRestriction::None) ++Restricted;
        if (Ref==Seen.Selected && Row.Eligible()) SelectedFound=true;
    }
    const auto Counts=SummarizeMembers(View,true);
    return SelectedFound && Counts.Valid && Card.Restricted==Restricted &&
        Card.Summary.Protected==Counts.Protected && Card.Summary.Reserved==Counts.Reserved &&
        Card.Summary.Available==Counts.Available-Restricted;
}
struct BasketNeighbor
{
    ItemRef Ref{};
    std::size_t Index=0,Rank=0,Count=0;
};

// Match only the stated relationship, never substitute one for the other.
// An equal recorded length does not establish equal shape or clearance.
inline std::optional<BasketNeighbor> BasketOriginMatch(const BasketReading& Seen,BasketLink Link,ItemRef After={})
{
    const auto& Note=Seen.Note;
    const auto& Card=Seen.Card;
    if ((Link!=BasketLink::Tree && Link!=BasketLink::Place) || !ValidBasketReading(Seen)) return {};
    struct Entry { ItemRef Ref; std::size_t Index; std::uint64_t Gap; };
    std::vector<Entry> Free;
    Free.reserve(Card.Rows.size());
    bool HeldFound=Seen.Selected==ItemRef{};
    std::vector<std::uint64_t> Histories;
    Histories.reserve(Card.Rows.size());
    for (std::size_t I=0;I<Card.Rows.size();++I)
    {
        const auto& Row=Card.Rows[I];
        const auto Ref=Row.Member.Ref;
        if (!ValidRef(Ref) || Ref.Item==Card.Group.Stack ||
            (I && Card.Rows[I-1].Member.Ref.Item>=Ref.Item)) return {};
        for (const auto Used:{Note.Basket,Note.Frame,Note.Fibers[0],Note.Fibers[1]})
            if (Ref.Item==Used.Item || Ref.History==Used.History) return {};
        Histories.push_back(Ref.History);
        if (!Row.Eligible()) continue;
        if (Ref==Seen.Selected) {HeldFound=true; continue;}
        if (!Row.Tree || !Row.Origin ||
            (Link==BasketLink::Tree ? Row.Tree!=Note.Tree : Row.Origin!=Note.Place) ||
            !ValidHistoryFacts(Row.Facts) || !(Row.Facts.Known&KnownLength)) continue;
        const auto A=Note.FrameFacts.LengthMm;
        const auto B=Row.Facts.LengthMm;
        Free.push_back({Ref,I,A>B ? A-B : B-A});
    }
    if (!HeldFound || Free.empty()) return {};
    std::sort(Histories.begin(),Histories.end());
    if (std::adjacent_find(Histories.begin(),Histories.end())!=Histories.end()) return {};
    std::sort(Free.begin(),Free.end(),[](const Entry& A,const Entry& B){
        return A.Gap!=B.Gap ? A.Gap<B.Gap : A.Ref.Item<B.Ref.Item;
    });
    std::size_t N=0;
    if (After!=ItemRef{})
    {
        const auto It=std::find_if(Free.begin(),Free.end(),[&](const Entry& E){return E.Ref==After;});
        if (It==Free.end()) return {};
        N=(std::size_t(It-Free.begin())+1)%Free.size();
    }
    return BasketNeighbor{Free[N].Ref,Free[N].Index,N+1,Free.size()};
}

// A count and a stack revision alone cannot detect a changed disclosure,
// a protected neighbor, a new pending pick or an amended weave.
inline bool SameBasketView(const BasketReading& Seen,const BasketReading& Live)
{
    const auto& A=Seen.Card;
    const auto& B=Live.Card;
    if (!ValidBasketReading(Seen) || !ValidBasketReading(Live) || Seen.Note!=Live.Note ||
        Seen.Selected!=Live.Selected || A.Group!=B.Group || A.Revision!=B.Revision ||
        A.Summary.Total!=B.Summary.Total || A.Summary.Available!=B.Summary.Available ||
        A.Summary.Protected!=B.Summary.Protected || A.Summary.Reserved!=B.Summary.Reserved ||
        A.Restricted!=B.Restricted || A.Rows.size()!=B.Rows.size()) return false;
    for (std::size_t I=0;I<B.Rows.size();++I)
    {
        const auto& X=A.Rows[I];
        const auto& Y=B.Rows[I];
        if (X.Member!=Y.Member || X.Restriction!=Y.Restriction || X.Tree!=Y.Tree ||
            X.Origin!=Y.Origin || X.Facts!=Y.Facts || X.GrainDegrees!=Y.GrainDegrees) return false;
    }
    return true;
}
}
