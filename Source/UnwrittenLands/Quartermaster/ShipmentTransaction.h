#pragma once

#include "CargoJourney.h"
#include "MaterialClaims.h"
#include "SupplyOrder.h"

namespace Quartermaster
{
// Cross-record transaction proposal for one sealed shipment containing a
// fully reserved continuous stock piece. The existing world authority must
// commit the changed graph/claims/supply/cargo together, rechecking physical
// support, exact current length, route consent and receiver capacity.
// This projection creates neither new goods nor an independent save store.
struct ShipmentBinding
{
    std::uint64_t Project=0,Claim=0,Piece=0;
    bool operator==(const ShipmentBinding&)const=default;
};
struct ShipmentState
{
    PackGraph Graph{};
    CargoJourney Cargo{};
    SupplyOrder Supply{};
    MaterialClaims Claims{};
    ShipmentBinding Bound{};
    bool operator==(const ShipmentState&) const=default;
};
inline bool ValidShipment(const ShipmentState& S)
{
    const auto& I=S.Supply.Intent;
    const auto& B=S.Bound;
    if(!ValidCargo(S.Cargo,S.Graph)||!ValidSupply(S.Supply)||!ValidClaims(S.Claims)||
        !B.Project||!B.Claim||!B.Piece||S.Claims.World!=S.Graph.World||
        I.World!=S.Graph.World||S.Cargo.Source!=I.Source||S.Cargo.Destination!=I.Destination||
        (S.Supply.Cargo && S.Supply.Cargo!=S.Cargo.Id))return false;
    bool Inside=false;
    for(std::size_t K=0;K<S.Cargo.Manifest.Count;++K)
        if(S.Cargo.Manifest.Items[K].Id==B.Piece && B.Piece!=S.Cargo.Item)Inside=true;
    if(!Inside)return false;
    const MaterialClaim* Claim=nullptr;
    for(const auto& C:S.Claims.Entries)if(C.Id==B.Claim)Claim=&C;
    const auto Phase=S.Supply.Phase;
    if(Phase==SupplyPhase::Reserved||Phase==SupplyPhase::InTransit) {
        if(!Claim||Claim->Project!=B.Project||Claim->Piece!=B.Piece||
            Claim->Part!=Segment{0,S.Supply.Amount}||Claim->Status!=ClaimStatus::Staged)return false;
        return Phase==SupplyPhase::Reserved?S.Cargo.Phase==CargoPhase::Prepared:S.Cargo.Phase==CargoPhase::Suspended;
    }
    // Terminal replay is bounded to the release receipt on this snapshot.
    if(Claim||S.Claims.Last.Step!=ClaimStep::Release||S.Claims.Last.Id!=B.Claim||
        S.Claims.Last.Project!=B.Project)return false;
    if(Phase==SupplyPhase::Arrived)return S.Cargo.Phase==CargoPhase::Arrived;
    if(Phase==SupplyPhase::Returned)return S.Cargo.Phase==CargoPhase::Returned;
    if(Phase==SupplyPhase::Cancelled)return S.Cargo.Phase==CargoPhase::Prepared;
    return false;
}
enum class ShipmentStep : std::uint8_t { Dispatch,Arrive,Return,Cancel };
struct ShipmentCommand
{
    std::uint64_t Sequence=0,GraphRevision=0,CargoRevision=0,SupplyRevision=0,ClaimRevision=0;
    ShipmentStep Step=ShipmentStep::Dispatch;
};
enum class ShipmentResult : std::uint8_t { Applied,Replay,Denied,Stale,Invalid,Blocked };
struct ShipmentPlan { ShipmentResult Status=ShipmentResult::Invalid; ShipmentState State{}; };
inline ShipmentPlan AdvanceShipment(const ShipmentState& S,const ShipmentCommand& C,SupplyTransitionFacts F)
{
    const auto Refuse=[&](ShipmentResult R){return ShipmentPlan{R,S};};
    if(!F.Authorized)return Refuse(ShipmentResult::Denied);
    if(!ValidShipment(S)||!C.Sequence)return Refuse(ShipmentResult::Invalid);
    SupplyStep SS;CargoStep CS;
    switch(C.Step) {
        case ShipmentStep::Dispatch:SS=SupplyStep::Dispatch;CS=CargoStep::Lift;break;
        case ShipmentStep::Arrive:SS=SupplyStep::Arrive;CS=CargoStep::Land;break;
        case ShipmentStep::Return:SS=SupplyStep::Return;CS=CargoStep::Return;break;
        case ShipmentStep::Cancel:SS=SupplyStep::Cancel;CS=CargoStep::Lift;break;
        default:return Refuse(ShipmentResult::Invalid);
    }
    const auto World=S.Graph.World;
    const auto CargoId=C.Step==ShipmentStep::Cancel?0:S.Cargo.Id;
    const SupplyCommand SC{World,S.Supply.Intent.Id,C.Sequence,C.SupplyRevision,SS,CargoId};
    const CargoOrder CC{World,S.Cargo.Id,C.Sequence,C.CargoRevision,C.GraphRevision,CS};
    const auto SP=AdvanceSupply(S.Supply,SC,F);
    if(SP.Status==SupplyResult::Replay) {
        if((C.Step==ShipmentStep::Cancel || S.Cargo.Last==CC) &&
            S.Claims.Revision==C.ClaimRevision+(C.Step!=ShipmentStep::Dispatch?1u:0u))
            return Refuse(ShipmentResult::Replay);
        return Refuse(ShipmentResult::Stale);
    }
    if(!F.ClaimAndCapacityHeld||!F.DestinationOrSupportClear||!F.ExactCustodyVerified)
        return Refuse(ShipmentResult::Denied);
    if(C.GraphRevision!=S.Graph.Revision||C.CargoRevision!=S.Cargo.Revision||
        C.SupplyRevision!=S.Supply.Revision||C.ClaimRevision!=S.Claims.Revision)
        return Refuse(ShipmentResult::Stale);
    if(SP.Status!=SupplyResult::Applied)return Refuse(ShipmentResult::Blocked);
    ShipmentState Next=S;Next.Supply=SP.Order;
    if(C.Step!=ShipmentStep::Cancel) {
        const auto CP=AdvanceCargo(S.Cargo,S.Graph,CC,{true,true,true});
        if(CP.Status!=CargoResult::Applied)return Refuse(ShipmentResult::Blocked);
        Next.Cargo=CP.Journey;Next.Graph=CP.Graph;
    }
    if(C.Step!=ShipmentStep::Dispatch) {
        if(S.Claims.Last.Sequence==std::numeric_limits<std::uint64_t>::max())
            return Refuse(ShipmentResult::Invalid);
        const ClaimOrder Release{World,S.Claims.Last.Sequence+1,S.Claims.Revision,
            S.Bound.Project,S.Bound.Claim,ClaimStep::Release};
        if(UpdateClaims(Next.Claims,Release,{},true)!=ClaimResult::Applied)
            return Refuse(ShipmentResult::Blocked);
    }
    return ValidShipment(Next)?ShipmentPlan{ShipmentResult::Applied,Next}:Refuse(ShipmentResult::Invalid);
}
}
