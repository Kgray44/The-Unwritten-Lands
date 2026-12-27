#pragma once
#include "IndividualHistory.h"
#include "MaterialMoisture.h"

namespace Quartermaster {
// Read-only authority boundary: the actual world owner must resolve a still-present
// individual source, actual species/contact/moisture and real interaction reach.
// This is a proposal, never an actor, persistent inventory, grant, or save owner.
struct GroundTwigObservation {
    std::uint64_t World=0,Revision=0,Object=0,Tree=0,Place=0,Material=0;
    std::uint64_t DryMilligrams=0,WaterMilligrams=0,LengthMillimetres=0,ConditionPpm=0;
    bool Present=false,FallenOak=false,WetHabitat=false,ContactVerified=false;
    bool operator==(const GroundTwigObservation&)const=default;
};
struct GatherTwigIntent {
    std::uint64_t World=0,WorldRevision=0,Stack=0,StackRevision=0,Source=0;
    std::uint64_t Item=0,History=0,Sequence=0,Actor=0,Transaction=0;
};
struct GatherTwigAccess {
    bool SourceOwnerAuthorized=false,InventoryOwnerAuthorized=false,InReach=false;
};
struct GroundTwigGatherProposal {
    PackResult Status=PackResult::Invalid;
    MemberStack Inventory{};
    GroundTwigObservation SourceAfter{};
    ItemHistory History{};
    std::uint64_t DryMilligrams=0,WaterMilligrams=0,Transaction=0;
};
inline GroundTwigGatherProposal PlanGroundTwigGather(const MemberStack& Before,
    std::span<const ItemHistory> Archive,const GroundTwigObservation& Source,
    const GatherTwigIntent& I,GatherTwigAccess A)
{
    const auto Refuse=[&](PackResult R){GroundTwigGatherProposal P;P.Status=R;P.Inventory=Before;P.SourceAfter=Source;return P;};
    if(!A.SourceOwnerAuthorized||!A.InventoryOwnerAuthorized||!A.InReach)return Refuse(PackResult::Denied);
    if(I.WorldRevision!=Source.Revision||I.StackRevision!=Before.Revision)return Refuse(PackResult::Stale);
    if(!ValidMemberStack(Before)||!I.World||I.World!=Source.World||I.World!=Before.World||
       I.Stack!=Before.Id||I.Source!=Source.Object||!Source.Object||!Source.Tree||!Source.Place||
       Source.Material!=Before.Material||!Source.Present||!Source.FallenOak||!Source.WetHabitat||!Source.ContactVerified||
       !I.Item||!I.History||!I.Sequence||!I.Actor||!I.Transaction||
       I.Item==Before.Id||Before.Count==Before.Members.size()||Before.Revision==UINT64_MAX||
       !Source.Revision||Source.Revision==UINT64_MAX||Archive.size()>4096||
       !Source.DryMilligrams||!Source.WaterMilligrams||Source.DryMilligrams>1000000000000ull||
       Source.WaterMilligrams>2*Source.DryMilligrams||!Source.LengthMillimetres||Source.LengthMillimetres>1000000||
       Source.ConditionPpm>1000000)return Refuse(PackResult::Invalid);
    for(const auto& H:Archive) {
        if(!ValidItemHistory(H)||H.World!=I.World||H.Item==I.Item||H.History==I.History||H.Sequence>=I.Sequence||
           (H.Kind==HistoryKind::Gathered&&H.Context==Source.Object))return Refuse(PackResult::Invalid);
    }
    for(std::size_t N=0;N<Before.Count;++N) {
        const auto R=Before.Members[N].Ref;
        if(R.Item==I.Item||R.History==I.History)return Refuse(PackResult::Invalid);
        if(std::count_if(Archive.begin(),Archive.end(),[&](const ItemHistory& H){
            return H.Item==R.Item&&H.History==R.History&&H.Material==Before.Material;
        })!=1)return Refuse(PackResult::Invalid);
    }
    // Existing history records integer grams/ppm. Keep exact mg alongside
    // the proposal; do not round a known fact or invent zero.
    ItemHistory H{I.World,I.History,I.Item,Source.Material,I.Sequence,Source.Place,Source.Tree,I.Actor,HistoryKind::Gathered};
    H.Context=Source.Object;H.Facts.Known=KnownLength|KnownCondition;
    H.Facts.LengthMm=Source.LengthMillimetres;H.Facts.ConditionPpm=Source.ConditionPpm;
    const auto Total=Source.DryMilligrams+Source.WaterMilligrams;
    if(Total%1000==0&&Total/1000<=1000000000) {H.Facts.Known|=KnownMass;H.Facts.MassGrams=Total/1000;}
    const auto MoistureNumerator=Source.WaterMilligrams*1000000ull;
    if(MoistureNumerator%Source.DryMilligrams==0) {H.Facts.Known|=KnownMoisture;H.Facts.MoisturePpm=MoistureNumerator/Source.DryMilligrams;}
    if(!ValidItemHistory(H))return Refuse(PackResult::Invalid);
    auto Next=Before;Next.Members[Next.Count++]={{I.Item,I.History}};
    std::sort(Next.Members.begin(),Next.Members.begin()+Next.Count,[](const StackMember& L,const StackMember& R){return L.Ref.Item<R.Ref.Item;});
    ++Next.Revision;if(!ValidMemberStack(Next))return Refuse(PackResult::Invalid);
    auto After=Source;After.Present=false;++After.Revision;
    return {PackResult::Ready,Next,After,H,Source.DryMilligrams,Source.WaterMilligrams,I.Transaction};
}
}
