#pragma once
#include "PackGraph.h"
#include <algorithm>
#include <span>
namespace Quartermaster
{
enum class StorePriority : std::uint8_t {Explicit,MatchingStack,Labelled,General};
struct DepositItem{std::uint64_t Id=0,Material=0;bool Allowed=false,Protected=false;};
struct DepositRoute{
    std::uint64_t Material=0,Store=0;
    StorePriority Priority=StorePriority::General;
    std::int32_t PathCost=0; // host-certified path cost, not straight-line distance
    bool Allowed=false,Reachable=false;
};
struct DepositResult{
    std::uint64_t Item=0,Destination=0;
    PackResult Status=PackResult::Invalid;
};
constexpr std::size_t MaxDepositRoutes=128;
struct DepositPlan
{
    PackResult Status=PackResult::Invalid;
    PackGraph Graph{};
    std::uint64_t Source=0;
    std::size_t Moved=0,Skipped=0;
    std::array<DepositResult,MaxPackNodes> Results{};
};
// One proposal for an ordinary local work area. Source rights, route and
// destination consent are facts from Core; this does not infer through walls,
// read private containers, unseal crates or perform a world transfer.
inline DepositPlan PlanDeposit(const PackGraph& G,std::uint64_t Source,std::uint64_t Revision,
    std::span<const DepositItem> Items,std::span<const DepositRoute> Routes,bool AllOrNothing)
{
    const auto Refuse=[&](PackResult S){DepositPlan P;P.Status=S;P.Graph=G;return P;};
    if(Revision!=G.Revision)return Refuse(PackResult::Stale);
    if(ValidateGraph(G)!=PackResult::Ready||!Source||FindPack(G,Source)==MaxPackNodes||
        Items.empty()||Items.size()>MaxPackNodes||Routes.size()>MaxDepositRoutes||
        G.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(PackResult::Invalid);
    std::array<DepositItem,MaxPackNodes> Ordered{};
    for(std::size_t I=0;I<Items.size();++I){
        if(!Items[I].Id||!Items[I].Material)return Refuse(PackResult::Invalid);
        for(std::size_t J=0;J<I;++J)if(Items[J].Id==Items[I].Id)return Refuse(PackResult::Invalid);
        Ordered[I]=Items[I];
    }
    std::array<DepositRoute,MaxDepositRoutes> Dest{};
    for(std::size_t I=0;I<Routes.size();++I){
        const auto& R=Routes[I];
        if(!R.Material||!R.Store||R.PathCost<0||static_cast<unsigned>(R.Priority)>static_cast<unsigned>(StorePriority::General))
            return Refuse(PackResult::Invalid);
        for(std::size_t J=0;J<I;++J)if(Routes[J].Material==R.Material&&Routes[J].Store==R.Store)return Refuse(PackResult::Invalid);
        Dest[I]=R;
    }
    std::sort(Ordered.begin(),Ordered.begin()+Items.size(),[](const auto& A,const auto& B){return A.Id<B.Id;});
    std::sort(Dest.begin(),Dest.begin()+Routes.size(),[](const auto& A,const auto& B){
        if(A.Priority!=B.Priority)return A.Priority<B.Priority;
        if(A.PathCost!=B.PathCost)return A.PathCost<B.PathCost;
        return A.Store<B.Store;
    });
    DepositPlan P;P.Graph=G;P.Source=Source;
    for(std::size_t I=0;I<Items.size();++I){
        const auto& E=Ordered[I];const auto N=FindPack(P.Graph,E.Id);
        auto& Summary=P.Results[I];Summary.Item=E.Id;
        if(N==MaxPackNodes||P.Graph.Nodes[N].Parent!=Source||!E.Allowed||E.Protected){Summary.Status=PackResult::Denied;}
        else if(P.Graph.Nodes[N].Pinned){Summary.Status=PackResult::Pinned;}
        else if(P.Graph.Nodes[N].Sealed||SealedAncestor(P.Graph,Source)){Summary.Status=PackResult::Sealed;}
        else {
            Summary.Status=PackResult::Denied;
            for(std::size_t J=0;J<Routes.size();++J){
                const auto& R=Dest[J];
                if(E.Material!=R.Material||R.Store==Source||!R.Allowed||!R.Reachable)continue;
                const auto Move=MovePack(P.Graph,{G.World,G.Revision,E.Id,R.Store,true,true,true});
                if(Move.Status==PackResult::Ready){P.Graph=Move.Graph;P.Graph.Revision=G.Revision;
                    Summary={E.Id,R.Store,PackResult::Ready};break;}
                Summary.Status=Move.Status;
            }
        }
        if(Summary.Status==PackResult::Ready)++P.Moved;else ++P.Skipped;
    }
    if(AllOrNothing&&P.Skipped)return Refuse(PackResult::Denied);
    if(!P.Moved){P.Status=PackResult::Unchanged;return P;}
    P.Graph.Revision=G.Revision+1;P.Status=PackResult::Ready;return P;
}
inline bool ValidDepositReceipt(const DepositPlan& P)
{
    if(P.Status!=PackResult::Ready||!P.Source||!P.Moved||P.Moved>MaxPackNodes||P.Skipped>MaxPackNodes-P.Moved||
       ValidateGraph(P.Graph)!=PackResult::Ready||FindPack(P.Graph,P.Source)==MaxPackNodes)return false;
    const auto Count=P.Moved+P.Skipped;std::size_t Moved=0;std::uint64_t Previous=0;
    for(std::size_t I=0;I<P.Results.size();++I){
        const auto& E=P.Results[I];
        if(I>=Count){if(E.Item||E.Destination||E.Status!=PackResult::Invalid)return false;continue;}
        if(!E.Item||E.Item<=Previous||static_cast<unsigned>(E.Status)>static_cast<unsigned>(PackResult::Unchanged))return false;
        Previous=E.Item;
        if(E.Status==PackResult::Ready){
            const auto N=FindPack(P.Graph,E.Item);
            if(!E.Destination||E.Destination==P.Source||N==MaxPackNodes||P.Graph.Nodes[N].Parent!=E.Destination)return false;
            ++Moved;
        }else if(E.Destination)return false;
    }
    return Moved==P.Moved;
}
struct UndoRoute {std::uint64_t Item=0,From=0;bool Allowed=false,Reachable=false;};
// Host resolves the original durable receipt, not a caller-supplied plan,
// and rechecks source capacity and every current item's return permission.
// Reverse all changes or none. Do not rewrite the old graph blindly.
inline PackPlan UndoDeposit(const DepositPlan& Receipt,std::uint64_t Source,const PackGraph& Current,
    std::uint64_t Revision,std::span<const UndoRoute> Facts)
{
    const auto Refuse=[&](PackResult S){return PackPlan{S,Current};};
    if(Revision!=Current.Revision||Receipt.Graph.Revision!=Revision||Receipt.Graph!=Current)
        return Refuse(PackResult::Stale);
    if(!ValidDepositReceipt(Receipt)||!Source||Receipt.Source!=Source||!Receipt.Moved||
        Receipt.Moved>MaxPackNodes||Facts.size()!=Receipt.Moved||Current.Revision==std::numeric_limits<std::uint64_t>::max()||
        ValidateGraph(Current)!=PackResult::Ready)return Refuse(PackResult::Invalid);
    auto N=Current;std::size_t Moved=0;
    for(const auto& E:Receipt.Results)if(E.Status==PackResult::Ready){
        if(++Moved>Receipt.Moved||!E.Item||!E.Destination)return Refuse(PackResult::Invalid);
        const UndoRoute* F=nullptr;
        for(const auto& Candidate:Facts)if(Candidate.Item==E.Item){
            if(F)return Refuse(PackResult::Invalid);
            F=&Candidate;
        }
        if(!F||!F->Allowed||!F->Reachable||F->From!=E.Destination)return Refuse(PackResult::Denied);
        const auto I=FindPack(N,E.Item);
        if(I==MaxPackNodes||N.Nodes[I].Parent!=E.Destination)return Refuse(PackResult::Stale);
        const auto Plan=MovePack(N,{Current.World,Revision,E.Item,Source,true,true,true});
        if(Plan.Status!=PackResult::Ready)return Refuse(Plan.Status);
        N=Plan.Graph;N.Revision=Revision;
    }
    if(Moved!=Receipt.Moved)return Refuse(PackResult::Invalid);
    N.Revision=Revision+1;return {PackResult::Ready,N};
}
}
