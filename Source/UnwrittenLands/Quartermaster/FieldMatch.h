#pragma once
#include "FieldStack.h"

namespace Quartermaster
{
// Build a reading order over the permitted facts. Never sort the inventory
// itself, change its member indices or turn an unknown value into a zero.
enum class Preference { Longest,Driest,Condition,Lightest,Nearest };
struct FieldMatch
{
    ItemRef Ref{};
    std::size_t Rank=0,Total=0;
};
inline FieldMatch FindLoose(const FieldCard& Card,Preference By,ItemRef After={},ItemRef Compare={})
{
    if (!Card.Summary.Valid || Card.Rows.size()!=Card.Summary.Total || !Card.Revision ||
        Card.Rows.size()>MaxStackMembers) return {};
    // The card is a reading surface, never authority to select or move stock.
    // Reconstruct its shape and disjoint counts before ranking. Do not trust
    // forged duplicates, enum values, or numeric values marked unknown.
    MemberStack View{Card.Group.World,Card.Group.Stack,Card.Revision,Card.Group.Material,Card.Rows.size()};
    std::size_t Restricted=0;
    for (std::size_t I=0; I<Card.Rows.size(); ++I)
    {
        const auto& Row=Card.Rows[I];
        if (static_cast<unsigned>(Row.Restriction)>static_cast<unsigned>(FieldRestriction::Unsuitable) ||
            !ValidHistoryFacts(Row.Facts)) return {};
        View.Members[I]=Row.Member;
        if (!Row.Member.Reserved && !Row.Member.Protected && Row.Restriction!=FieldRestriction::None)
            ++Restricted;
    }
    const auto Counts=SummarizeMembers(View,true);
    if (!Counts.Valid || Card.Restricted!=Restricted || Card.Summary.Protected!=Counts.Protected ||
        Card.Summary.Reserved!=Counts.Reserved || Card.Summary.Available!=Counts.Available-Restricted)
        return {};
    std::uint64_t Length=0;
    if (By==Preference::Nearest)
    {
        for (const auto& R:Card.Rows)
            if (ValidRef(Compare) && R.Member.Ref==Compare && R.Restriction!=FieldRestriction::OtherOwner &&
                ValidHistoryFacts(R.Facts) && (R.Facts.Known&KnownLength)) Length=R.Facts.LengthMm;
        if (!Length) return {};
    }
    struct Match { ItemRef Ref; std::uint64_t Score; };
    std::vector<Match> Matches;
    for (const auto& R:Card.Rows)
    {
        const auto& F=R.Facts;
        if (!R.Eligible() || !ValidRef(R.Member.Ref) || !ValidHistoryFacts(F)) continue;
        std::uint64_t Value=0;
        switch (By)
        {
        case Preference::Longest:
            if (!(F.Known&KnownLength)) continue;
            Value=UINT64_MAX-F.LengthMm;
            break;
        case Preference::Driest:
            if (!(F.Known&KnownMoisture)) continue;
            Value=F.MoisturePpm;
            break;
        case Preference::Condition:
            if (!(F.Known&KnownCondition)) continue;
            Value=1000000-F.ConditionPpm;
            break;
        case Preference::Lightest:
            if (!(F.Known&KnownMass)) continue;
            Value=F.MassGrams;
            break;
        case Preference::Nearest:
            if (!(F.Known&KnownLength) || R.Member.Ref==Compare) continue;
            Value=F.LengthMm>Length ? F.LengthMm-Length : Length-F.LengthMm;
            break;
        default: return {};
        }
        Matches.push_back({R.Member.Ref,Value});
    }
    if (Matches.empty()) return {};
    std::sort(Matches.begin(),Matches.end(),[](const Match& A,const Match& B){
        return A.Score!=B.Score ? A.Score<B.Score : A.Ref.Item<B.Ref.Item;
    });
    const auto It=std::find_if(Matches.begin(),Matches.end(),[&](const Match& M){return M.Ref==After;});
    const auto I=It==Matches.end() ? 0 : (std::size_t(It-Matches.begin())+1)%Matches.size();
    return {Matches[I].Ref,I+1,Matches.size()};
}
}
