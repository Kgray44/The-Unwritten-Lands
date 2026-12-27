#pragma once

#include "../Quartermaster/IndividualHistory.h"
#include "../Artisan/Inheritance.h"

namespace Keepsake
{
namespace QM = Quartermaster;
using Id = std::uint64_t;

// Proposed edits only. The inventory owner compares the revision at commit.
// Never release protection to feed the ordinary salvage or recipe selectors.
struct Mark
{
    Id World{}, Stack{}, Revision{};
    QM::ItemRef Subject{};
    bool Keep{};
};

inline bool ProposeMark(const QM::MemberStack& Stock, Mark Request, bool Allowed, QM::MemberStack& Out)
{
    if (!Allowed || !QM::ValidMemberStack(Stock) || Request.World != Stock.World ||
        Request.Stack != Stock.Id || Request.Revision != Stock.Revision || Stock.Revision == UINT64_MAX)
        return false;
    for (std::size_t I = 0; I < Stock.Count; ++I)
    {
        const auto& Member = Stock.Members[I];
        if (Member.Ref != Request.Subject) continue;
        if (Member.Reserved || Member.Protected == Request.Keep) return false;
        Out = Stock;
        Out.Members[I].Protected = Request.Keep;
        ++Out.Revision;
        return true;
    }
    return false;
}

// Bind an admitted Artisan repair to the existing object. Supplies, measured
// condition, operation identity and fresh history keys belong to the host.
inline bool BindRepair(const QM::MemberStack& Stock, Id Revision, const QM::ItemHistory& Before,
                       const Artisan::HistoryProposal& Repair, const QM::ItemHistory& After,
                       bool Admitted, QM::MemberStack& Out)
{
    const auto& Story = Repair.State;
    if (!Admitted || !Repair.Valid || Repair.Replay || !Story.Count || Story.Count > Story.Entries.size() ||
        !QM::ValidMemberStack(Stock) || Stock.Revision != Revision || Revision == UINT64_MAX ||
        !QM::ValidItemHistory(Before) || !QM::ValidItemHistory(After) ||
        Before.World != Stock.World || Before.Material != Stock.Material ||
        After.World != Stock.World || After.Material != Stock.Material ||
        After.Kind != QM::HistoryKind::Repaired || After.Sequence <= Before.Sequence ||
        After.Parents[0] != QM::ItemRef{Before.Item, Before.History} ||
        Story.World != Stock.World || Story.Id != Before.Item || Story.LastSequence != After.Sequence)
        return false;
    const auto& Last = Story.Entries[Story.Count - 1];
    if (Last.Event != Artisan::HistoryEvent::Repaired || Last.World != Story.World ||
        Last.Item != Story.Id || Last.Sequence != Story.LastSequence) return false;
    for (std::size_t I = 0; I < Stock.Count; ++I)
    {
        const auto& Member = Stock.Members[I];
        if (Member.Ref != After.Parents[0]) continue;
        if (Member.Reserved || !Member.Protected || !Story.Protected) return false;
        auto Next = Stock;
        Next.Members[I].Ref.History = After.History;
        ++Next.Revision;
        if (!QM::ValidMemberStack(Next)) return false;
        Out = Next;
        return true;
    }
    return false;
}
}
