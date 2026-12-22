#pragma once

#include "PackGraph.h"
#include <algorithm>

namespace Quartermaster
{
// The host owns the support reservation and measures rig capacity/clearance.
// This record is a manifest/receipt, never a competing owner of the objects.
enum class CargoPhase : std::uint8_t { Invalid, Prepared, Suspended, Arrived, Returned };
enum class CargoStep : std::uint8_t { Lift, Land, Return };
enum class CargoResult : std::uint8_t { Applied, Replay, Denied, Stale, Conflict, Invalid, Blocked };
struct CargoOrder
{
    std::uint64_t World=0,Journey=0,Sequence=0,Revision=0,GraphRevision=0;
    CargoStep Step=CargoStep::Lift;
    bool operator==(const CargoOrder&) const = default;
};
struct CargoManifest
{
    std::size_t Count=0;
    std::array<PackNode,MaxPackNodes> Items{};
    bool operator==(const CargoManifest&) const = default;
};
inline CargoManifest CaptureCargo(const PackGraph& G,std::uint64_t Item)
{
    CargoManifest M;
    if (ValidateGraph(G)!=PackResult::Ready) return M;
    const auto Root=FindPack(G,Item);
    // Bare rigid objects are already indivisible payloads. Containers
    // must still be intentionally sealed; never treat loose contents as a
    // single manifest merely because they occupy the same support.
    if (Root==MaxPackNodes || (G.Nodes[Root].Container && !G.Nodes[Root].Sealed) ||
        !G.Nodes[Root].Parent) return M;
    for (std::size_t I=0;I<G.Count;++I) {
        auto A=G.Nodes[I].Id;
        while(A && A!=Item) A=G.Nodes[FindPack(G,A)].Parent;
        if(A==Item) {
            auto N=G.Nodes[I];
            if(N.Id==Item) N.Parent=0; // Support is checked independently.
            M.Items[M.Count++]=N;
        }
    }
    std::sort(M.Items.begin(),M.Items.begin()+M.Count,
        [](const PackNode& A,const PackNode& B){return A.Id<B.Id;});
    return M;
}
struct CargoJourney
{
    std::uint64_t World=0,Id=0,Revision=0,Item=0,Source=0,Rig=0,Destination=0;
    CargoPhase Phase=CargoPhase::Invalid;
    CargoOrder Last{};
    CargoManifest Manifest{};
    bool operator==(const CargoJourney&) const = default;
};
inline bool CargoSupport(const PackGraph& G,std::uint64_t Id)
{
    const auto I=FindPack(G,Id);
    return I!=MaxPackNodes && G.Nodes[I].Container;
}
inline bool ValidCargo(const CargoJourney& J,const PackGraph& G)
{
    if(!J.World || J.World!=G.World || !J.Id || !J.Item || !J.Source || !J.Rig ||
        !J.Destination || J.Source==J.Rig || J.Rig==J.Destination || J.Source==J.Destination ||
        J.Item==J.Rig || J.Item==J.Destination || J.Item==J.Source ||
        !J.Manifest.Count || J.Manifest!=CaptureCargo(G,J.Item)) return false;
    std::uint64_t Support=0;
    switch(J.Phase) {
        case CargoPhase::Prepared:
            if(J.Revision || J.Last!=CargoOrder{}) return false;
            Support=J.Source;break;
        case CargoPhase::Suspended:
            if(J.Revision!=1 || J.Last.Step!=CargoStep::Lift) return false;
            Support=J.Rig;break;
        case CargoPhase::Arrived:
            if(J.Revision!=2 || J.Last.Step!=CargoStep::Land) return false;
            Support=J.Destination;break;
        case CargoPhase::Returned:
            if(J.Revision!=2 || J.Last.Step!=CargoStep::Return) return false;
            Support=J.Source;break;
        default:return false;
    }
    if(J.Revision && (J.Last.World!=J.World || J.Last.Journey!=J.Id ||
        J.Last.Revision!=J.Revision-1 || J.Last.Sequence<J.Revision ||
        !J.Last.GraphRevision || J.Last.GraphRevision>=G.Revision)) return false;
    return CargoSupport(G,Support) && G.Nodes[FindPack(G,J.Item)].Parent==Support;
}
inline CargoJourney PrepareCargo(const PackGraph& G,std::uint64_t Id,std::uint64_t Item,
    std::uint64_t Rig,std::uint64_t Destination,bool HostApproved)
{
    if(!HostApproved || !Id || !CargoSupport(G,Rig) || !CargoSupport(G,Destination))return {};
    const auto M=CaptureCargo(G,Item);
    if(!M.Count) return {};
    const auto& N=G.Nodes[FindPack(G,Item)];
    if(N.Pinned)return {};
    CargoJourney J{G.World,Id,0,Item,N.Parent,Rig,Destination,CargoPhase::Prepared,{},M};
    // Early refusal for impossible self/descendant destinations; actual support
    // fit and motion conditions must be checked again at the handoff.
    for(std::size_t I=0;I<M.Count;++I)
        if(M.Items[I].Id==Rig || M.Items[I].Id==Destination) return {};
    return ValidCargo(J,G)?J:CargoJourney{};
}
struct CargoFacts { bool SourceAllowed=false, DestinationAllowed=false, SecureAndClear=false; };
struct CargoPlan
{
    CargoResult Status=CargoResult::Invalid;
    CargoJourney Journey{};
    PackGraph Graph{};
    PackResult FitReason=PackResult::Invalid;
};
inline CargoPlan AdvanceCargo(const CargoJourney& J,const PackGraph& G,const CargoOrder& C,CargoFacts F)
{
    const auto Refuse=[&](CargoResult R,PackResult Fit=PackResult::Invalid){return CargoPlan{R,J,G,Fit};};
    if(!F.SourceAllowed || !F.DestinationAllowed || !F.SecureAndClear) return Refuse(CargoResult::Denied);
    if(!ValidCargo(J,G) || !C.Sequence || C.World!=J.World || C.Journey!=J.Id)
        return Refuse(CargoResult::Invalid);
    if(C.Sequence==J.Last.Sequence) return Refuse(C==J.Last?CargoResult::Replay:CargoResult::Conflict);
    if(C.Sequence<J.Last.Sequence || C.Revision!=J.Revision || C.GraphRevision!=G.Revision)
        return Refuse(CargoResult::Stale);
    CargoPhase Next;
    std::uint64_t Dest=0;
    if(J.Phase==CargoPhase::Prepared && C.Step==CargoStep::Lift) {Next=CargoPhase::Suspended;Dest=J.Rig;}
    else if(J.Phase==CargoPhase::Suspended && C.Step==CargoStep::Land) {Next=CargoPhase::Arrived;Dest=J.Destination;}
    else if(J.Phase==CargoPhase::Suspended && C.Step==CargoStep::Return) {Next=CargoPhase::Returned;Dest=J.Source;}
    else return Refuse(CargoResult::Invalid);
    const auto Move=MovePack(G,{J.World,G.Revision,J.Item,Dest,true,true,true});
    if(Move.Status!=PackResult::Ready)return Refuse(CargoResult::Blocked,Move.Status);
    auto New=J;New.Phase=Next;New.Last=C;++New.Revision;
    if(!ValidCargo(New,Move.Graph)) return Refuse(CargoResult::Invalid);
    return {CargoResult::Applied,New,Move.Graph,PackResult::Ready};
}
}
