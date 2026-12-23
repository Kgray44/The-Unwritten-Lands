#pragma once
#include "PackGraph.h"
#include <span>

namespace Quartermaster
{
// Slot IDs are existing physical support nodes in the host's custody view.
// Masks describe qualified exclusive body regions and compatible gear types;
// they are not invented by cosmetic wardrobe previews.
struct MountSlot {std::uint64_t Support=0,ExclusiveRegions=0,AllowedKinds=0;};
struct MountRequest
{
    std::uint64_t World=0,Revision=0,Item=0,Target=0,Stash=0,Kind=0;
    bool AllowStash=false,SafeStationary=false,Authorized=false;
};
enum class MountResult : std::uint8_t {Ready,NeedsStash,Blocked,Denied,Stale,Invalid,Unchanged};
struct MountPlan {MountResult Status=MountResult::Invalid;PackGraph Graph{};std::uint64_t Displaced=0;};
inline MountPlan PlanMountSwap(const PackGraph& G,std::span<const MountSlot> Slots,const MountRequest& R)
{
    const auto Refuse=[&](MountResult Why,std::uint64_t Displaced=0){return MountPlan{Why,G,Displaced};};
    if(R.World!=G.World||R.Revision!=G.Revision)return Refuse(MountResult::Stale);
    if(!R.Authorized||!R.SafeStationary)return Refuse(MountResult::Denied);
    if(ValidateGraph(G)!=PackResult::Ready||Slots.empty()||Slots.size()>16||!R.Kind||
        (R.Kind&(R.Kind-1))||G.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(MountResult::Invalid);
    const auto K=FindPack(G,R.Item);
    if(K==MaxPackNodes||!G.Nodes[K].Parent)return Refuse(MountResult::Invalid);
    std::size_t Target=Slots.size();
    std::uint64_t Person=0;
    std::array<std::uint64_t,16> Occupants{};
    for(std::size_t I=0;I<Slots.size();++I) {
        const auto& S=Slots[I];const auto A=FindPack(G,S.Support);
        if(A==MaxPackNodes||!G.Nodes[A].Container||!G.Nodes[A].Parent||
            !S.ExclusiveRegions||!S.AllowedKinds)return Refuse(MountResult::Invalid);
        if(!Person)Person=G.Nodes[A].Parent;
        if(G.Nodes[A].Parent!=Person)return Refuse(MountResult::Invalid);
        for(std::size_t J=0;J<I;++J)if(Slots[J].Support==S.Support)return Refuse(MountResult::Invalid);
        for(std::size_t J=0;J<G.Count;++J)if(G.Nodes[J].Parent==S.Support) {
            if(Occupants[I])return Refuse(MountResult::Invalid);
            Occupants[I]=G.Nodes[J].Id;
        }
        if(S.Support==R.Target)Target=I;
    }
    if(Target==Slots.size()||!(Slots[Target].AllowedKinds&R.Kind))return Refuse(MountResult::Blocked);
    for(std::size_t I=0;I<Slots.size();++I)for(std::size_t J=0;J<I;++J)
        if(Occupants[I]&&Occupants[J]&&(Slots[I].ExclusiveRegions&Slots[J].ExclusiveRegions))
            return Refuse(MountResult::Invalid);
    if(Occupants[Target]==R.Item)return Refuse(MountResult::Unchanged);
    std::uint64_t Displaced=0;
    for(std::size_t I=0;I<Slots.size();++I)if(Occupants[I]&&Occupants[I]!=R.Item&&
        (Slots[I].ExclusiveRegions&Slots[Target].ExclusiveRegions)) {
        if(Displaced)return Refuse(MountResult::Blocked); // more than one conflicting item, explicit rearrangement
        Displaced=Occupants[I];
    }
    auto Next=G;
    if(Displaced) {
        if(!R.AllowStash)return Refuse(MountResult::NeedsStash,Displaced);
        for(const auto& S:Slots)if(R.Stash==S.Support)return Refuse(MountResult::Blocked,Displaced);
        if(R.Stash==R.Item||R.Stash==R.Target||R.Stash==Person)return Refuse(MountResult::Blocked,Displaced);
        const auto Drop=MovePack(G,{R.World,R.Revision,Displaced,R.Stash,true,true,true});
        if(Drop.Status!=PackResult::Ready)return Refuse(MountResult::Blocked,Displaced);
        Next=Drop.Graph;Next.Revision=G.Revision;
    }
    const auto Mount=MovePack(Next,{R.World,R.Revision,R.Item,R.Target,true,true,true});
    if(Mount.Status!=PackResult::Ready)return Refuse(MountResult::Blocked,Displaced);
    return {MountResult::Ready,Mount.Graph,Displaced};
}
}
