#pragma once
#include "SupplyOrder.h"
#include <array>

namespace Quartermaster
{
// Single material/unit domain and one authoritative stock/space snapshot.
// Existing holds are already deducted in Facts; active edges supply only
// duplicate/cycle detection. New proposals share capacity within this batch.
// Host must atomically acquire the exact goods and receiving holds, not use
// this as a second allocation ledger or pretend a route carries cargo.
constexpr std::size_t MaxQueueRequests=32,MaxActiveRoutes=64;
struct RouteEdge { std::uint64_t Order=0,Source=0,Destination=0; };
struct QueueRequest
{
    SupplyIntent Intent{};
    SupplyFacts Facts{};
    bool ProjectPriority=false;
    std::uint64_t RequestTick=0;
    bool AlreadyOpen=false;
};
enum class QueueStatus : std::uint8_t { Invalid,Proposed,Unavailable,Denied,Cycle };
struct QueueEntry { QueueStatus Status=QueueStatus::Invalid;SupplyOrder Order{}; };
struct QueuePlan
{
    bool Valid=false;
    std::array<QueueEntry,MaxQueueRequests> Entries{};
};
inline bool RoutePath(std::span<const RouteEdge> Edges,std::uint64_t Start,std::uint64_t Goal)
{
    std::array<std::uint64_t,MaxActiveRoutes+MaxQueueRequests+1> Seen{};
    std::size_t Count=1;Seen[0]=Start;
    for(std::size_t I=0;I<Count;++I) {
        if(Seen[I]==Goal)return true;
        for(const auto& E:Edges)if(E.Source==Seen[I]) {
            if(std::find(Seen.begin(),Seen.begin()+Count,E.Destination)==Seen.begin()+Count) {
                if(Count==Seen.size())return true; // conservatively fail closed
                Seen[Count++]=E.Destination;
            }
        }
    }
    return false;
}
inline QueuePlan PlanSupplyQueue(std::uint64_t World,std::uint64_t Material,std::uint64_t Snapshot,
    std::span<const QueueRequest> Requests,std::span<const RouteEdge> Active)
{
    if(!World||!Material||!Snapshot||Requests.empty()||Requests.size()>MaxQueueRequests||Active.size()>MaxActiveRoutes)return {};
    std::array<RouteEdge,MaxActiveRoutes+MaxQueueRequests> Edges{};
    std::size_t EdgeCount=0;
    for(const auto& E:Active) {
        if(!E.Order||!E.Source||!E.Destination||E.Source==E.Destination||
            RoutePath({Edges.data(),EdgeCount},E.Destination,E.Source))return {};
        for(std::size_t I=0;I<EdgeCount;++I)if(Edges[I].Order==E.Order)return {};
        Edges[EdgeCount++]=E;
    }
    std::array<std::size_t,MaxQueueRequests> Rank{};
    for(std::size_t I=0;I<Requests.size();++I) {
        const auto& R=Requests[I];const auto& A=R.Intent;
        if(!ValidIntent(A)||A.World!=World||A.Material!=Material||!R.RequestTick)return {};
        const auto& F=R.Facts;
        if(F.Free<0||F.Inbound<0||F.Surplus<0||F.ReceiverSpace<0||F.TransportCapacity<0||F.LongestContinuous<0)return {};
        for(const auto& E:Active)if(E.Order==A.Id)return {};
        for(std::size_t J=0;J<I;++J) {
            const auto& Q=Requests[J];const auto& B=Q.Intent;
            if(A.Id==B.Id || (A.Source==B.Source&&R.Facts.Surplus!=Q.Facts.Surplus) ||
                (A.Destination==B.Destination&&(R.Facts.Free!=Q.Facts.Free||
                 R.Facts.Inbound!=Q.Facts.Inbound||R.Facts.ReceiverSpace!=Q.Facts.ReceiverSpace)) ||
                (A.Route==B.Route&&R.Facts.TransportCapacity!=Q.Facts.TransportCapacity))return {};
        }
        Rank[I]=I;
    }
    std::sort(Rank.begin(),Rank.begin()+Requests.size(),[&](std::size_t A,std::size_t B){
        const auto& L=Requests[A];const auto& R=Requests[B];
        if(L.ProjectPriority!=R.ProjectPriority)return L.ProjectPriority;
        if(L.RequestTick!=R.RequestTick)return L.RequestTick<R.RequestTick;
        return L.Intent.Id<R.Intent.Id;
    });
    QueuePlan P;P.Valid=true;
    for(std::size_t K=0;K<Requests.size();++K) {
        const auto I=Rank[K];const auto& R=Requests[I];auto F=R.Facts;
        if(RoutePath({Edges.data(),EdgeCount},R.Intent.Destination,R.Intent.Source)){
            P.Entries[I].Status=QueueStatus::Cycle;continue;
        }
        for(std::size_t J=0;J<Requests.size();++J) {
            if(P.Entries[J].Status!=QueueStatus::Proposed)continue;
            const auto& O=P.Entries[J].Order;
            if(O.Intent.Source==R.Intent.Source)F.Surplus=std::max<std::int64_t>(0,F.Surplus-O.Amount);
            if(O.Intent.Destination==R.Intent.Destination) {
                if(F.Inbound<0||O.Amount>std::numeric_limits<std::int64_t>::max()-F.Inbound)return {};
                F.Inbound+=O.Amount;F.ReceiverSpace=std::max<std::int64_t>(0,F.ReceiverSpace-O.Amount);
            }
            if(O.Intent.Route==R.Intent.Route)F.TransportCapacity=std::max<std::int64_t>(0,F.TransportCapacity-O.Amount);
        }
        // A scalar surplus cannot prove a second continuous run on the same
        // source. Require a refreshed exact stock view for the next one.
        if(R.Intent.MinimumContinuous>0) {
            bool Shared=false;
            for(const auto& Q:P.Entries)if(Q.Status==QueueStatus::Proposed&&Q.Order.Intent.Source==R.Intent.Source)Shared=true;
            if(Shared){P.Entries[I].Status=QueueStatus::Unavailable;continue;}
        }
        const auto Plan=ReserveSupply(R.Intent,F,Snapshot,R.AlreadyOpen);
        if(Plan.Status==SupplyResult::Applied) {
            P.Entries[I]={QueueStatus::Proposed,Plan.Order};
            Edges[EdgeCount++]={R.Intent.Id,R.Intent.Source,R.Intent.Destination};
        } else if(Plan.Status==SupplyResult::Unavailable)P.Entries[I].Status=QueueStatus::Unavailable;
        else if(Plan.Status==SupplyResult::Denied)P.Entries[I].Status=QueueStatus::Denied;
        else return {};
    }
    return P;
}
}
