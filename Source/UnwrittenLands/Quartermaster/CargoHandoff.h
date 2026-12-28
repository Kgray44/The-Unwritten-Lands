#pragma once
#include "CargoJourney.h"
#include "IndividualHistory.h"
#include <memory>
#include <span>
#include <vector>

namespace Quartermaster::Handoff
{
// Historical records supplied by the two authenticated ends of a delivery.
// These describe a completed haul. They cannot authorize a future move.
using Id=std::uint64_t;
struct Address
{
    Id World=0,Journey=0,Generation=0,Giver=0,Receiver=0,Source=0,Rig=0,Destination=0;
    Id Tree=0,Separation=0,Release=0,Mount=0;
    ItemRef Root{};
    bool operator==(const Address&) const=default;
};
enum class End : std::uint8_t { Release, Receive };
struct Endorsement
{
    Address For{};
    End Side=End::Release;
    Id Owner=0,Visit=0,Operation=0,Sequence=0;
    bool Authorized=false,InReach=false,Confirmed=false;
    // Both ends retain their own ordered list. Matching only a sealed
    // container's outside label cannot establish custody of its contents.
    std::vector<ItemRef> Manifest;
    bool operator==(const Endorsement&) const=default;
};
struct Passage
{
    Address For{};
    Endorsement Offered{},Accepted{};
    CargoOrder Lift{},Land{};
    CargoFacts RigCheck{},LandingCheck{};
    // Index follows the canonical sorted sealed manifest, never the UI.
    std::vector<ItemRef> Members;
};
inline bool Paired(const Passage& P)
{
    const auto& A=P.For;
    const auto& L=P.Offered;
    const auto& R=P.Accepted;
    if (!A.World || !A.Journey || !A.Generation || !A.Giver || !A.Receiver || !A.Source ||
        !A.Rig || !A.Destination || !A.Mount || !ValidRef(A.Root) || L.For!=A || R.For!=A ||
        L.Owner!=A.Giver || R.Owner!=A.Receiver || L.Side!=End::Release || R.Side!=End::Receive ||
        P.Members.empty() || P.Members.size()>MaxPackNodes ||
        L.Manifest!=P.Members || R.Manifest!=P.Members ||
        !L.Authorized || !L.InReach || !L.Confirmed || !R.Authorized || !R.InReach || !R.Confirmed ||
        !L.Operation || !R.Operation || L.Operation==R.Operation || !L.Visit || !R.Visit ||
        (A.Giver!=A.Receiver && L.Visit==R.Visit) || !L.Sequence || R.Sequence<=L.Sequence ||
        P.Lift.Step!=CargoStep::Lift || P.Land.Step!=CargoStep::Land ||
        P.Lift.Sequence!=L.Sequence || P.Land.Sequence!=R.Sequence ||
        P.Lift.World!=A.World || P.Land.World!=A.World || P.Lift.Journey!=A.Journey || P.Land.Journey!=A.Journey ||
        P.Lift.Revision!=0 || P.Land.Revision!=1 || !P.Lift.GraphRevision ||
        P.Lift.GraphRevision>UINT64_MAX-2 || P.Land.GraphRevision!=P.Lift.GraphRevision+1 ||
        A.Source==A.Rig || A.Rig==A.Destination || A.Source==A.Destination ||
        A.Root.Item==A.Source || A.Root.Item==A.Rig || A.Root.Item==A.Destination) return false;
    // A detached waybill must not bless a malformed manifest or unrelated
    // journey even before the separate graph/provenance readback.
    bool Root=false;
    for (std::size_t I=0;I<P.Members.size();++I)
    {
        const auto M=P.Members[I];
        if (!ValidRef(M) || (I && P.Members[I-1].Item>=M.Item) ||
            M.Item==A.Source || M.Item==A.Rig || M.Item==A.Destination) return false;
        for (std::size_t J=0;J<I;++J)
            if (P.Members[J].History==M.History) return false;
        if (M==A.Root) Root=true;
    }
    return Root;
}
// Value observation of one already checked bare member. Address includes
// the immutable release, separation, giver, receiver, mount, next generation
// and root item/history. A waybill is neither permission nor a saved grant.
struct Waybill
{
    Address For{};
    Id ReleaseVisit=0,ReceiveVisit=0,ReleaseOperation=0,ReceiveOperation=0;
    CargoOrder Lift{},Land{};
    bool operator==(const Waybill&) const=default;
};
inline Waybill Single(const Passage& P)
{
    if (!Paired(P) || P.Members.size()!=1 || P.Members.front()!=P.For.Root ||
        !P.For.Tree || !P.For.Separation || !P.For.Release ||
        !P.RigCheck.SourceAllowed || !P.RigCheck.DestinationAllowed || !P.RigCheck.SecureAndClear ||
        !P.LandingCheck.SourceAllowed || !P.LandingCheck.DestinationAllowed || !P.LandingCheck.SecureAndClear)
        return {};
    return {P.For,P.Offered.Visit,P.Accepted.Visit,P.Offered.Operation,P.Accepted.Operation,P.Lift,P.Land};
}
// Replay both accepted edges over the independently retained last support.
// The current caller must still check access, generation and mounted owner.
// No persisted grant or role is reused as live permission.
inline bool Arrived(const Passage& P,const PackGraph& Before,const PackGraph& Actual,
                    std::span<const ItemHistory> Provenance)
{
    if (!Paired(P) || Before.World!=P.For.World || Actual.World!=P.For.World ||
        !Before.Revision || Before.Revision>UINT64_MAX-2 || Actual.Revision!=Before.Revision+2 ||
        Provenance.size()!=P.Members.size() ||
        ValidateGraph(Before)!=PackResult::Ready || ValidateGraph(Actual)!=PackResult::Ready) return false;
    const auto& A=P.For;
    const auto J=PrepareCargo(Before,A.Journey,A.Root.Item,A.Rig,A.Destination,P.Offered.Authorized);
    if (J.Phase!=CargoPhase::Prepared || J.Source!=A.Source || J.Manifest.Count!=P.Members.size()) return false;
    bool Root=false;
    for (std::size_t I=0;I<J.Manifest.Count;++I)
    {
        const auto& H=Provenance[I];
        const auto& N=J.Manifest.Items[I];
        if (!ValidItemHistory(H) || H.World!=A.World || H.Item!=N.Id ||
            P.Members[I]!=ItemRef{N.Id,H.History} ||
            (!N.Container && (H.Facts.Known&KnownMass) &&
                H.Facts.MassGrams!=Id(N.Shell.MassGrams))) return false;
        if (N.Id==A.Root.Item) Root=P.Members[I]==A.Root;
        for (std::size_t K=0;K<I;++K)
            if (P.Members[K].History==H.History) return false;
    }
    if (!Root) return false;
    const auto Lift=std::make_unique<CargoPlan>(AdvanceCargo(J,Before,P.Lift,P.RigCheck));
    if (Lift->Status!=CargoResult::Applied || Lift->Journey.Phase!=CargoPhase::Suspended) return false;
    const auto Land=std::make_unique<CargoPlan>(AdvanceCargo(Lift->Journey,Lift->Graph,P.Land,P.LandingCheck));
    return Land->Status==CargoResult::Applied && Land->Journey.Phase==CargoPhase::Arrived &&
        Land->Journey.Manifest==J.Manifest && Land->Graph==Actual;
}
}
