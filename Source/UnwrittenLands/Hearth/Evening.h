#pragma once

#include "Arrangement.h"
#include "../Quartermaster/SettlementLedger.h"

namespace Hearth
{
// Owner-selected, already existing stock only. The same transfer serves
// a place setting or stages an admitted combustible at the fire. It does
// not create food, debit fuel, light a lamp or give Hearth inventory.
enum class Purpose { Fuel, Supper };
struct Delivery
{
    Guid Target{};
    ItemId World{}, Revision{}, Item{}, From{}, To{};
    Purpose Use{};
    bool operator==(const Delivery&) const = default;
};
struct Service
{
    Delivery Live;
    bool Allowed{}, Suitable{}, FreeHand{}, Clear{}, ReceiverAllows{};
};

inline Quartermaster::PackPlan Offer(const Links<Guid>& Room,const Quartermaster::PackGraph& Stock,
    const Delivery& Seen,const Service& Authority)
{
    using namespace Quartermaster;
    const auto Reject=[&](PackResult R){ return PackPlan{R,Stock}; };
    if (!Room.Valid() || Seen!=Authority.Live || Seen.World!=Stock.World || Seen.Revision!=Stock.Revision)
        return Reject(PackResult::Stale);
    if (Seen.Use>Purpose::Supper || Seen.Target!=(Seen.Use==Purpose::Fuel ? Room.Fire : Room.Table) ||
        !Seen.From || !Seen.To || Seen.From==Seen.To || !Authority.Suitable || !Authority.FreeHand)
        return Reject(PackResult::Denied);
    const auto I=FindPack(Stock,Seen.Item);
    if (I==MaxPackNodes || Stock.Nodes[I].Container || Stock.Nodes[I].Parent!=Seen.From)
        return Reject(PackResult::Stale);
    return MovePack(Stock,{Seen.World,Seen.Revision,Seen.Item,Seen.To,
        Authority.Allowed,Authority.ReceiverAllows,Authority.Clear});
}

// Read only the host-filtered fire store and the admitted world clock.
// Do not infer a burn rate from two snapshots. Feed, removals and use
// come from the actual interval receipt, in a single material and unit.
struct FireSample
{
    Guid Home{}, Fire{};
    ItemId World{}, Store{}, Material{}, Tick{}, Revision{};
    std::int64_t Grams{};
    bool Lit{};
};
inline FireSample Observe(FireSample S,std::span<const Quartermaster::StockView> Rows)
{
    using namespace Quartermaster;
    if (S.Home==Guid{} || S.Fire==Guid{} || !S.Store || Rows.size()>1024) return {};
    for (const auto& Row:Rows)
        if (!Row.Visible || Row.Material!=S.Material || Row.Store!=S.Store || Row.Unit!=StockUnit::Gram ||
            !Row.LocalReachable || Row.State!=StockState::Free || Row.Protected) return {};
    const auto Stock=SummarizeStock(S.World,S.Revision,S.Material,StockUnit::Gram,Rows);
    if (!Stock.Valid) return {};
    S.Grams=Stock.Free;
    return S;
}

struct Interval
{
    ItemId From{},Until{};
    std::int64_t Fed{},Removed{},Spent{};
    bool Paused{},Verified{};
};
enum class Comparison { Pending, Mismatch, Balanced };
inline Comparison Compare(const FireSample& A,const FireSample& B,const Interval& Work)
{
    if (!Work.Verified || !A.Revision || !B.Revision) return Comparison::Pending;
    auto Total=A.Grams;
    if (!A.World || !A.Material || !A.Store || A.Home==Guid{} || A.Fire==Guid{} ||
        A.Home!=B.Home || A.Fire!=B.Fire || A.World!=B.World || A.Material!=B.Material || A.Store!=B.Store ||
        B.Revision<A.Revision || A.Tick!=Work.From || B.Tick!=Work.Until || B.Tick<A.Tick ||
        Work.Removed<0 || Work.Spent<0 || B.Grams<0 || !Quartermaster::AddBounded(Total,Work.Fed) ||
        Work.Removed>Total || Work.Spent>Total-Work.Removed || Total-Work.Removed-Work.Spent!=B.Grams ||
        (Work.Paused && (A.Tick!=B.Tick || Work.Fed || Work.Spent || Work.Removed || A.Lit!=B.Lit)) ||
        (Work.Spent && A.Tick==B.Tick) || (A.Revision==B.Revision && (Work.Fed || Work.Spent || Work.Removed)))
        return Comparison::Mismatch;
    return Comparison::Balanced;
}
}
