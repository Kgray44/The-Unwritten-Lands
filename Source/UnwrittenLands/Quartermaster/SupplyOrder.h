#pragma once

#include "TransportMath.h"

namespace Quartermaster
{
// A bounded order receipt for one real source/destination allocation. Units
// belong to the chosen material definition; no arbitrary conversion or stock
// creation. Host must commit source claim + receiver capacity together.
struct SupplyIntent
{
    std::uint64_t World=0,Id=0,Source=0,Destination=0,Material=0,Route=0;
    std::int64_t Low=0,Target=0,Bundle=0,MinimumContinuous=0;
    bool operator==(const SupplyIntent&) const = default;
};
struct SupplyFacts
{
    std::int64_t Free=0,Inbound=0,Surplus=0,ReceiverSpace=0,TransportCapacity=0,LongestContinuous=0;
    bool SourceAllowed=false,ReceiverAllowed=false,RouteQualified=false;
};
enum class SupplyPhase : std::uint8_t { Invalid, Reserved, InTransit, Arrived, Cancelled, Returned };
enum class SupplyStep : std::uint8_t { Dispatch, Arrive, Cancel, Return };
enum class SupplyResult : std::uint8_t { Applied, Replay, Conflict, Invalid, Unavailable, Denied, Stale, Blocked };
struct SupplyCommand
{
    std::uint64_t World=0,Order=0,Sequence=0,Revision=0;
    SupplyStep Step=SupplyStep::Dispatch;
    std::uint64_t Cargo=0;
    bool operator==(const SupplyCommand&) const = default;
};
struct SupplyOrder
{
    SupplyIntent Intent{};
    std::uint64_t Snapshot=0,Revision=0,Cargo=0;
    std::int64_t Amount=0,Remaining=0,Projected=0;
    SupplyPhase Phase=SupplyPhase::Invalid;
    SupplyCommand Last{};
    bool operator==(const SupplyOrder&) const = default;
};
struct SupplyPlan { SupplyResult Status=SupplyResult::Invalid; SupplyOrder Order{}; };
inline bool ValidIntent(const SupplyIntent& I)
{
    return I.World && I.Id && I.Source && I.Destination && I.Source!=I.Destination &&
        I.Material && I.Route && I.Low>=0 && I.Target>I.Low && I.Bundle>0 &&
        I.MinimumContinuous>=0 && I.MinimumContinuous<=I.Target;
}
inline bool ValidSupply(const SupplyOrder& O)
{
    const auto& I=O.Intent;
    if(!ValidIntent(I) || !O.Snapshot || O.Amount<=0 || O.Amount%I.Bundle ||
        O.Amount<I.MinimumContinuous || O.Projected<0 || O.Projected>=I.Target ||
        O.Amount>I.Target-O.Projected || O.Remaining!=I.Target-O.Projected-O.Amount) return false;
    if(O.Phase==SupplyPhase::Reserved)
        return O.Revision==1 && !O.Cargo && O.Last==SupplyCommand{};
    if(O.Last.World!=I.World || O.Last.Order!=I.Id || !O.Last.Sequence ||
        O.Last.Revision!=O.Revision-1 || O.Last.Cargo!=O.Cargo) return false;
    switch(O.Phase) {
        case SupplyPhase::InTransit: return O.Revision==2 && O.Cargo && O.Last.Step==SupplyStep::Dispatch;
        case SupplyPhase::Arrived: return O.Revision==3 && O.Cargo && O.Last.Step==SupplyStep::Arrive;
        case SupplyPhase::Cancelled: return O.Revision==2 && !O.Cargo && O.Last.Step==SupplyStep::Cancel;
        case SupplyPhase::Returned: return O.Revision==3 && O.Cargo && O.Last.Step==SupplyStep::Return;
        default:return false;
    }
}
inline SupplyPlan ReserveSupply(const SupplyIntent& I,const SupplyFacts& F,
    std::uint64_t Snapshot,bool AlreadyOpen,const SupplyOrder* Prior=nullptr)
{
    if(!ValidIntent(I)||!Snapshot)return {};
    if(!F.SourceAllowed||!F.ReceiverAllowed||!F.RouteQualified)return {SupplyResult::Denied};
    if(Prior) {
        if(!ValidSupply(*Prior)||Prior->Intent!=I||Prior->Snapshot!=Snapshot) return {SupplyResult::Conflict,*Prior};
        return {SupplyResult::Replay,*Prior};
    }
    if(F.Free<0||F.Inbound<0||F.Surplus<0||F.ReceiverSpace<0||F.TransportCapacity<0||
        F.LongestContinuous<0||F.Inbound>std::numeric_limits<std::int64_t>::max()-F.Free) return {};
    const auto Projected=F.Free+F.Inbound;
    if(Projected>=I.Target||(!AlreadyOpen&&Projected>=I.Low)||F.LongestContinuous<I.MinimumContinuous)
        return {SupplyResult::Unavailable};
    auto Amount=std::min({I.Target-Projected,F.Surplus,F.ReceiverSpace,F.TransportCapacity});
    Amount-=Amount%I.Bundle;
    if(Amount<=0||Amount<I.MinimumContinuous)return {SupplyResult::Unavailable};
    return {SupplyResult::Applied,{I,Snapshot,1,0,Amount,I.Target-Projected-Amount,Projected,SupplyPhase::Reserved,{}}};
}
struct SupplyTransitionFacts
{
    bool Authorized=false, ClaimAndCapacityHeld=false, DestinationOrSupportClear=false,
        ExactCustodyVerified=false;
};
inline SupplyPlan AdvanceSupply(const SupplyOrder& O,const SupplyCommand& C,SupplyTransitionFacts F)
{
    const auto Refuse=[&](SupplyResult S){return SupplyPlan{S,O};};
    if(!ValidSupply(O)||C.World!=O.Intent.World||C.Order!=O.Intent.Id||!C.Sequence) return Refuse(SupplyResult::Invalid);
    if(!F.Authorized)return Refuse(SupplyResult::Denied);
    if(C.Sequence==O.Last.Sequence)return Refuse(C==O.Last?SupplyResult::Replay:SupplyResult::Conflict);
    if(C.Sequence<O.Last.Sequence||C.Revision!=O.Revision)return Refuse(SupplyResult::Stale);
    if(!F.ClaimAndCapacityHeld||!F.DestinationOrSupportClear||!F.ExactCustodyVerified)return Refuse(SupplyResult::Blocked);
    auto N=O;
    if(O.Phase==SupplyPhase::Reserved && C.Step==SupplyStep::Dispatch && C.Cargo)
        {N.Phase=SupplyPhase::InTransit;N.Cargo=C.Cargo;}
    else if(O.Phase==SupplyPhase::Reserved && C.Step==SupplyStep::Cancel && !C.Cargo)
        {N.Phase=SupplyPhase::Cancelled;}
    else if(O.Phase==SupplyPhase::InTransit && C.Cargo==O.Cargo && C.Step==SupplyStep::Arrive)
        {N.Phase=SupplyPhase::Arrived;}
    else if(O.Phase==SupplyPhase::InTransit && C.Cargo==O.Cargo && C.Step==SupplyStep::Return)
        {N.Phase=SupplyPhase::Returned;}
    else return Refuse(SupplyResult::Blocked);
    N.Last=C;++N.Revision;
    if(!ValidSupply(N))return Refuse(SupplyResult::Invalid);
    return {SupplyResult::Applied,N};
}
}
