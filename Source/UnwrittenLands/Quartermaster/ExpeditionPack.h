#pragma once

#include "PackGraph.h"
#include <span>

namespace Quartermaster
{
// Resolved exact identities, ordered from the player's preferred arrangement,
// with only current authorized destinations. A preset itself owns no stock.
struct ExpeditionNeed
{
    std::uint64_t Item=0;
    bool Required=false;
    std::size_t Count=0;
    std::array<std::uint64_t,4> Destinations{};
    bool HostAllowsSourceAndDestinations=false;
};
enum class ExpeditionStatus : std::uint8_t { Ready, Partial, RequiredUnavailable, SearchLimit, Invalid, Stale };
struct ExpeditionPlan
{
    ExpeditionStatus Status=ExpeditionStatus::Invalid;
    PackGraph Graph{};
    std::size_t MissingRequired=0, MissingOptional=0, Trials=0;
};
constexpr std::size_t MaxExpeditionNeeds=8, MaxExpeditionTrials=256;
inline ExpeditionPlan PlanExpedition(const PackGraph& G,std::uint64_t World,std::uint64_t Revision,
    std::span<const ExpeditionNeed> Needs,bool AllowPartial)
{
    ExpeditionPlan Result{ExpeditionStatus::Invalid,G};
    if (World!=G.World || Revision!=G.Revision) {Result.Status=ExpeditionStatus::Stale;return Result;}
    if (ValidateGraph(G)!=PackResult::Ready || Needs.empty() || Needs.size()>MaxExpeditionNeeds ||
        Revision==std::numeric_limits<std::uint64_t>::max()) return Result;
    std::size_t TotalRequired=0,TotalOptional=0;
    for (std::size_t I=0; I<Needs.size(); ++I) {
        const auto& N=Needs[I];
        if (!N.Item || !N.Count || N.Count>N.Destinations.size()) return Result;
        for (std::size_t J=0; J<I; ++J) if (Needs[J].Item==N.Item) return Result;
        for (std::size_t J=0; J<N.Count; ++J) {
            if (!N.Destinations[J]) return Result;
            for (std::size_t K=0; K<J; ++K) if (N.Destinations[J]==N.Destinations[K]) return Result;
        }
        N.Required ? ++TotalRequired : ++TotalOptional;
    }
    std::size_t BestRequired=0,BestOptional=0;
    bool Found=false,Limited=false;
    PackGraph Best=G;
    // Explore preferred placements first, including a skip branch. A successful
    // alternative is a proposal only, not permission to commit it after a change.
    const auto Search=[&](auto&& Self,const PackGraph& Current,std::size_t I,std::size_t Req,std::size_t Opt)->void {
        if (Found && BestRequired==TotalRequired && BestOptional==TotalOptional) return;
        if (++Result.Trials>MaxExpeditionTrials) {Limited=true;return;}
        if (I==Needs.size()) {
            if (!Found || Req>BestRequired || (Req==BestRequired && Opt>BestOptional)) {
                Found=true;BestRequired=Req;BestOptional=Opt;Best=Current;
            }
            return;
        }
        const auto& N=Needs[I];
        const auto K=FindPack(Current,N.Item);
        if (N.HostAllowsSourceAndDestinations && K!=MaxPackNodes) {
            for (std::size_t J=0; J<N.Count && !Limited; ++J) {
                const auto Dest=N.Destinations[J];
                const auto HitReq=Req+(N.Required?1u:0u),HitOpt=Opt+(N.Required?0u:1u);
                if (Current.Nodes[K].Parent==Dest) {
                    Self(Self,Current,I+1,HitReq,HitOpt);
                } else {
                    auto P=MovePack(Current,{World,Revision,N.Item,Dest,true,true,true});
                    if (P.Status==PackResult::Ready) {
                        // A batch is one authority revision; intermediate states are never published.
                        P.Graph.Revision=Revision;
                        Self(Self,P.Graph,I+1,HitReq,HitOpt);
                    }
                }
            }
        }
        if (!Limited) Self(Self,Current,I+1,Req,Opt);
    };
    Search(Search,G,0,0,0);
    if (Result.Trials>MaxExpeditionTrials) Result.Trials=MaxExpeditionTrials;
    Result.MissingRequired=TotalRequired-BestRequired;
    Result.MissingOptional=TotalOptional-BestOptional;
    if (Limited && Result.MissingRequired) {Result.Status=ExpeditionStatus::SearchLimit;return Result;}
    if (Result.MissingRequired && !AllowPartial) {Result.Status=ExpeditionStatus::RequiredUnavailable;return Result;}
    Result.Status=Result.MissingRequired?ExpeditionStatus::Partial:ExpeditionStatus::Ready;
    if (!(Best==G)) ++Best.Revision;
    Result.Graph=Best;
    return Result;
}
}
