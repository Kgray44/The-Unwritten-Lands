#pragma once
#include "ExpeditionPack.h"
#include <algorithm>

namespace Quartermaster
{
// Role definitions are intentions. The caller resolves actual local approved
// item identities and legal mounts/containers, never free copies or remote
// stock. This adds bounded substitution to the same packing proposal.
struct PresetCandidate
{
    std::uint64_t Item=0;
    bool Equivalent=false,HostAllowed=false;
    std::size_t Count=0;
    std::array<std::uint64_t,4> Destinations{};
};
struct PresetRole
{
    std::uint64_t Id=0;
    bool Required=false,AllowEquivalent=false;
    std::uint64_t Preferred=0;
    std::size_t Count=0;
    std::array<PresetCandidate,6> Options{};
};
enum class PresetStatus : std::uint8_t { Ready,Partial,RequiredUnavailable,SearchLimit,Invalid,Stale };
struct PresetPlan
{
    PresetStatus Status=PresetStatus::Invalid;
    PackGraph Graph{};
    std::array<std::uint64_t,MaxExpeditionNeeds> Choices{};
    std::size_t MissingRequired=0,MissingOptional=0,Trials=0;
};
inline PresetPlan PlanPreset(const PackGraph& G,std::uint64_t World,std::uint64_t Revision,
    std::span<const PresetRole> Roles,bool AllowPartial)
{
    PresetPlan R{PresetStatus::Invalid,G};
    if(World!=G.World||Revision!=G.Revision){R.Status=PresetStatus::Stale;return R;}
    if(ValidateGraph(G)!=PackResult::Ready||Roles.empty()||Roles.size()>MaxExpeditionNeeds)return R;
    std::size_t NeedRequired=0,NeedOptional=0;
    for(std::size_t I=0;I<Roles.size();++I) {
        const auto& Role=Roles[I];
        if(!Role.Id||Role.Count>Role.Options.size())return R;
        Role.Required?++NeedRequired:++NeedOptional;
        for(std::size_t J=0;J<I;++J)if(Roles[J].Id==Role.Id)return R;
        for(std::size_t J=0;J<Role.Count;++J) {
            const auto& C=Role.Options[J];
            if(!C.Item||!C.Count||C.Count>C.Destinations.size())return R;
            for(std::size_t K=0;K<J;++K)if(Role.Options[K].Item==C.Item)return R;
            for(std::size_t K=0;K<C.Count;++K) {
                if(!C.Destinations[K])return R;
                for(std::size_t L=0;L<K;++L)if(C.Destinations[L]==C.Destinations[K])return R;
            }
        }
    }
    constexpr std::size_t MaxPlans=32,MaxVisits=512;
    std::size_t Visits=0,Count=0,BestReq=0,BestOpt=0;
    bool Found=false,Limited=false;
    std::array<ExpeditionNeed,MaxExpeditionNeeds> Needs{};
    std::array<std::size_t,MaxExpeditionNeeds> RoleIndices{};
    PackGraph Best=G;
    const auto Search=[&](auto&& Self,std::size_t I)->void {
        if(Found&&BestReq==NeedRequired&&BestOpt==NeedOptional)return;
        if(++Visits>MaxVisits||R.Trials>=MaxPlans){Limited=true;return;}
        if(I==Roles.size()) {
            ++R.Trials;
            PackGraph Packed=G;
            if(Count) {
                const auto P=PlanExpedition(G,World,Revision,{Needs.data(),Count},true);
                if(P.Status==ExpeditionStatus::SearchLimit){Limited=true;return;}
                if(P.Status!=ExpeditionStatus::Ready&&P.Status!=ExpeditionStatus::Partial)return;
                Packed=P.Graph;
            }
            std::size_t Req=0,Opt=0;
            std::array<std::uint64_t,MaxExpeditionNeeds> Choices{};
            for(std::size_t J=0;J<Count;++J) {
                const auto& N=Needs[J];const auto Node=FindPack(Packed,N.Item);
                if(Node==MaxPackNodes)continue;
                const auto Parent=Packed.Nodes[Node].Parent;
                if(std::find(N.Destinations.begin(),N.Destinations.begin()+N.Count,Parent)!=N.Destinations.begin()+N.Count) {
                    Choices[RoleIndices[J]]=N.Item;
                    N.Required?++Req:++Opt;
                }
            }
            if(!Found||Req>BestReq||(Req==BestReq&&Opt>BestOpt)){
                BestReq=Req;BestOpt=Opt;Found=true;Best=Packed;R.Choices=Choices;
            }
            return;
        }
        const auto& Role=Roles[I];
        std::array<std::size_t,6> Order{};
        for(std::size_t J=0;J<Role.Count;++J)Order[J]=J;
        const auto Prefer=[&](std::size_t L,std::size_t Q) {
            const auto& A=Role.Options[L];const auto& B=Role.Options[Q];
            if((A.Item==Role.Preferred)!=(B.Item==Role.Preferred))return A.Item==Role.Preferred;
            return A.Item<B.Item;
        };
        for(std::size_t J=1;J<Role.Count;++J) {
            const auto Value=Order[J];std::size_t K=J;
            while(K&&Prefer(Value,Order[K-1])) {Order[K]=Order[K-1];--K;}
            Order[K]=Value;
        }
        for(std::size_t K=0;K<Role.Count&&!Limited;++K) {
            const auto& C=Role.Options[Order[K]];
            if(!C.HostAllowed||(C.Equivalent&&!Role.AllowEquivalent)||
                (Role.Preferred&&C.Item!=Role.Preferred&&(!C.Equivalent||!Role.AllowEquivalent))||
                FindPack(G,C.Item)==MaxPackNodes)continue;
            bool Used=false;
            for(std::size_t J=0;J<Count;++J)if(Needs[J].Item==C.Item)Used=true;
            if(Used)continue;
            RoleIndices[Count]=I;Needs[Count++]={C.Item,Role.Required,C.Count,C.Destinations,true};
            Self(Self,I+1);--Count;
        }
        if(!Limited)Self(Self,I+1);
    };
    Search(Search,0);
    R.MissingRequired=NeedRequired-BestReq;R.MissingOptional=NeedOptional-BestOpt;
    if((Limited&&R.MissingRequired)||!Found){R.Status=PresetStatus::SearchLimit;R.Choices={};return R;}
    if(R.MissingRequired&&!AllowPartial){R.Status=PresetStatus::RequiredUnavailable;R.Choices={};return R;}
    R.Graph=Best;R.Status=R.MissingRequired?PresetStatus::Partial:PresetStatus::Ready;
    return R;
}
}
