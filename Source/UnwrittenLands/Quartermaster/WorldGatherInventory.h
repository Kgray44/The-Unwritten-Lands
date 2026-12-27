#pragma once
#include "WorldGatherProposal.h"

namespace Quartermaster {
// One bounded authoritative gather-phase event image, not a second inventory
// alongside the practice state. The current inventory and source tombstones
// derive from the baseline plus committed exact receipts. A future world owner
// must include this image in its coherent save/restore transaction and use
// its source tombstones before exposing ground objects. No user files here.
constexpr std::size_t MaxGatherPriorHistory=64,MaxGatherTransactions=24;
struct WorldGatherReceipt {
    GroundTwigObservation Source{};
    GatherTwigIntent Intent{};
    bool operator==(const WorldGatherReceipt& R)const {
        const auto& A=Intent;const auto& B=R.Intent;
        return Source==R.Source&&A.World==B.World&&A.WorldRevision==B.WorldRevision&&A.Stack==B.Stack&&
            A.StackRevision==B.StackRevision&&A.Source==B.Source&&A.Item==B.Item&&A.History==B.History&&
            A.Sequence==B.Sequence&&A.Actor==B.Actor&&A.Transaction==B.Transaction;
    }
};
struct WorldGatherInventory {
    std::uint64_t World=0,BaseRevision=0;
    MemberStack Baseline{};
    std::size_t PriorCount=0,ReceiptCount=0;
    std::array<ItemHistory,MaxGatherPriorHistory> Prior{};
    std::array<WorldGatherReceipt,MaxGatherTransactions> Receipts{};
    bool operator==(const WorldGatherInventory&)const=default;
};
struct WorldGatherView {
    bool Valid=false;
    std::uint64_t Revision=0;
    MemberStack Stack{};
    std::size_t Count=0;
    std::array<ItemHistory,MaxGatherPriorHistory+MaxGatherTransactions> Archive{};
};
namespace WorldGatherDetail {
// One fresh caller-owned bounded view: boolean early exits must not create a
// distinct large value-return temporary at every failure branch in debug
// builds. Partial scratch is never exposed by the public read API.
inline bool BuildView(const WorldGatherInventory& S,WorldGatherView& V)
{
    if(!S.World||!S.BaseRevision||!ValidMemberStack(S.Baseline)||S.Baseline.World!=S.World||
       S.PriorCount>S.Prior.size()||S.ReceiptCount>S.Receipts.size())return false;
    V.Revision=S.BaseRevision;V.Stack=S.Baseline;
    for(std::size_t N=0;N<S.Prior.size();++N) {
        const auto& H=S.Prior[N];
        if(N>=S.PriorCount){if(H!=ItemHistory{})return false;continue;}
        if(!ValidItemHistory(H)||H.World!=S.World)return false;
        for(std::size_t J=0;J<N;++J) {
            const auto& Other=S.Prior[J];
            if(Other.History==H.History||Other.Sequence==H.Sequence||
               (H.Kind==HistoryKind::Gathered&&Other.Kind==HistoryKind::Gathered&&H.Context&&H.Context==Other.Context))return false;
        }
        const ItemHistory* Previous=nullptr;
        for(std::size_t J=0;J<S.PriorCount;++J) {
            const auto& Other=S.Prior[J];
            if(Other.Item==H.Item&&Other.Sequence<H.Sequence&&(!Previous||Other.Sequence>Previous->Sequence))Previous=&Other;
        }
        if(H.Kind==HistoryKind::Gathered||H.Kind==HistoryKind::Crafted) {if(Previous)return false;}
        else if(!Previous||H.Parents[0]!=ItemRef{Previous->Item,Previous->History})return false;
        if(TraceHistory(H,{S.Prior.data(),S.PriorCount},true).Status!=HistoryStatus::Complete)return false;
        V.Archive[V.Count++]=H;
    }
    for(std::size_t N=0;N<V.Stack.Count;++N) {
        const auto R=V.Stack.Members[N].Ref;
        const auto End=V.Archive.begin()+V.Count;
        const auto H=std::find_if(V.Archive.begin(),End,[&](const ItemHistory& E){return E.Item==R.Item&&E.History==R.History&&E.Material==V.Stack.Material;});
        if(H==End||std::any_of(V.Archive.begin(),End,[&](const ItemHistory& E){return E.Item==R.Item&&E.Sequence>H->Sequence;}))return false;
    }
    for(std::size_t N=0;N<S.Receipts.size();++N) {
        const auto& R=S.Receipts[N];
        if(N>=S.ReceiptCount){if(!(R==WorldGatherReceipt{}))return false;continue;}
        if(R.Source.Revision!=V.Revision||R.Intent.WorldRevision!=V.Revision)return false;
        for(std::size_t J=0;J<N;++J)
            if(S.Receipts[J].Intent.Transaction==R.Intent.Transaction||S.Receipts[J].Source.Object==R.Source.Object)return false;
        const auto P=PlanGroundTwigGather(V.Stack,{V.Archive.data(),V.Count},R.Source,R.Intent,{true,true,true});
        if(P.Status!=PackResult::Ready||P.SourceAfter.Present||P.SourceAfter.Revision!=V.Revision+1)return false;
        V.Stack=P.Inventory;V.Revision=P.SourceAfter.Revision;V.Archive[V.Count++]=P.History;
    }
    V.Valid=true;return true;
}
inline bool Valid(const WorldGatherInventory& S)
{
    WorldGatherView V;
    return BuildView(S,V);
}
}
inline WorldGatherView ReadWorldGather(const WorldGatherInventory& S)
{
    WorldGatherView V;
    const WorldGatherView Invalid{};
    if(!WorldGatherDetail::BuildView(S,V))return Invalid;
    return V;
}
inline bool BeginWorldGatherInventory(std::uint64_t World,std::uint64_t Revision,const MemberStack& Stack,
    std::span<const ItemHistory> Prior,WorldGatherInventory& Out)
{
    if(Prior.size()>MaxGatherPriorHistory)return false;
    WorldGatherInventory S;S.World=World;S.BaseRevision=Revision;S.Baseline=Stack;S.PriorCount=Prior.size();
    std::copy(Prior.begin(),Prior.end(),S.Prior.begin());
    if(!WorldGatherDetail::Valid(S))return false;
    Out=S;return true;
}
enum class WorldGatherResult : std::uint8_t {Applied,Replay,Conflict,Denied,Stale,Invalid,Capacity};
inline WorldGatherResult CommitWorldGather(WorldGatherInventory& S,const GroundTwigObservation& Source,
    const GatherTwigIntent& Intent,GatherTwigAccess Access)
{
    if(!Access.SourceOwnerAuthorized||!Access.InventoryOwnerAuthorized||!Access.InReach)return WorldGatherResult::Denied;
    const auto V=ReadWorldGather(S);if(!V.Valid)return WorldGatherResult::Invalid;
    for(std::size_t N=0;N<S.ReceiptCount;++N) {
        const auto& R=S.Receipts[N];
        if(R.Intent.Transaction==Intent.Transaction) {
            auto Tombstone=R.Source;Tombstone.Present=false;++Tombstone.Revision;
            return WorldGatherReceipt{R.Source,Intent}==R&&(Source==R.Source||Source==Tombstone)?
                WorldGatherResult::Replay:WorldGatherResult::Conflict;
        }
        if(R.Source.Object==Source.Object)return WorldGatherResult::Conflict;
    }
    if(V.Revision!=Source.Revision||V.Revision!=Intent.WorldRevision)return WorldGatherResult::Stale;
    if(S.ReceiptCount==S.Receipts.size())return WorldGatherResult::Capacity;
    const auto P=PlanGroundTwigGather(V.Stack,{V.Archive.data(),V.Count},Source,Intent,Access);
    if(P.Status!=PackResult::Ready)return P.Status==PackResult::Stale?WorldGatherResult::Stale:WorldGatherResult::Invalid;
    auto Next=S;Next.Receipts[Next.ReceiptCount++]={Source,Intent};
    if(!WorldGatherDetail::Valid(Next))return WorldGatherResult::Invalid;
    S=Next;return WorldGatherResult::Applied;
}
enum class WorldGatherSourceDisposition : std::uint8_t {Invalid,NotRetired,Retired};
inline WorldGatherSourceDisposition ReadWorldGatherSource(const WorldGatherInventory& S,std::uint64_t Object)
{
    if(!Object||!WorldGatherDetail::Valid(S))return WorldGatherSourceDisposition::Invalid;
    for(std::size_t N=0;N<S.ReceiptCount;++N)if(S.Receipts[N].Source.Object==Object)return WorldGatherSourceDisposition::Retired;
    for(std::size_t N=0;N<S.PriorCount;++N)
        if(S.Prior[N].Kind==HistoryKind::Gathered&&S.Prior[N].Context==Object)return WorldGatherSourceDisposition::Retired;
    return WorldGatherSourceDisposition::NotRetired; // not proof of physical source existence
}
// Read-only projection of one exact accepted domain receipt. The ordinary
// world/inventory owner must authorize the read and independently prove
// actual source removal, real custody and durable native save. This contains
// no native assertion, grants no item, and persists no second history.
enum class WorldGatherEvidenceStatus : std::uint8_t {Invalid,Denied,Missing,Ready};
struct WorldGatherEvidenceKey {
    std::uint64_t World=0,Stack=0,Actor=0,Transaction=0,Source=0;
};
struct WorldGatherCommittedEvidence {
    WorldGatherEvidenceStatus Status=WorldGatherEvidenceStatus::Invalid;
    WorldGatherEvidenceKey Key{};
    ItemRef Ref{};
    ItemHistory History{};
    std::uint64_t WorldBefore=0,WorldAfter=0,StackBefore=0,StackAfter=0;
    std::size_t MembersBefore=0,MembersAfter=0,CurrentMembers=0;
    std::uint64_t DryMilligrams=0,WaterMilligrams=0,LengthMillimetres=0,ConditionPpm=0;
    bool DomainSourceRetired=false;
};
inline WorldGatherCommittedEvidence ReadWorldGatherCommittedEvidence(const WorldGatherInventory& S,
    WorldGatherEvidenceKey K,bool Authorized)
{
    using E=WorldGatherEvidenceStatus;
    const auto Refuse=[](E Status){WorldGatherCommittedEvidence R;R.Status=Status;return R;};
    if(!Authorized)return Refuse(E::Denied);
    if(!K.World||!K.Stack||!K.Actor||!K.Transaction||!K.Source||
       K.World!=S.World||K.Stack!=S.Baseline.Id)return Refuse(E::Invalid);
    WorldGatherView V;
    if(!WorldGatherDetail::BuildView(S,V))return Refuse(E::Invalid);
    for(std::size_t N=0;N<S.ReceiptCount;++N){
        const auto& R=S.Receipts[N];const auto& I=R.Intent;
        if(I.Transaction!=K.Transaction)continue;
        if(I.World!=K.World||I.Stack!=K.Stack||I.Actor!=K.Actor||I.Source!=K.Source||
           R.Source.Object!=K.Source||I.WorldRevision==UINT64_MAX||I.StackRevision==UINT64_MAX)
            return Refuse(E::Missing);
        const auto& H=V.Archive[S.PriorCount+N];
        const ItemRef Ref{I.Item,I.History};
        if(H.Item!=Ref.Item||H.History!=Ref.History||H.Kind!=HistoryKind::Gathered||
           H.Context!=K.Source||H.NaturalSource!=R.Source.Tree||H.Actor!=K.Actor||
           H.Material!=R.Source.Material||H.World!=K.World)return Refuse(E::Invalid);
        const auto End=V.Stack.Members.begin()+V.Stack.Count;
        // In this bounded gather-only phase, every accepted receipt has an
        // exact current member. Later crafting/transport must provide their
        // own accepted custody transition, never infer it from this view.
        if(std::count_if(V.Stack.Members.begin(),End,[&](const StackMember& M){return M.Ref==Ref;})!=1)
            return Refuse(E::Invalid);
        WorldGatherCommittedEvidence Out;
        Out.Status=E::Ready;Out.Key=K;Out.Ref=Ref;Out.History=H;
        Out.WorldBefore=I.WorldRevision;Out.WorldAfter=I.WorldRevision+1;
        Out.StackBefore=I.StackRevision;Out.StackAfter=I.StackRevision+1;
        Out.MembersBefore=S.Baseline.Count+N;Out.MembersAfter=Out.MembersBefore+1;
        Out.CurrentMembers=V.Stack.Count;
        Out.DryMilligrams=R.Source.DryMilligrams;Out.WaterMilligrams=R.Source.WaterMilligrams;
        Out.LengthMillimetres=R.Source.LengthMillimetres;Out.ConditionPpm=R.Source.ConditionPpm;
        Out.DomainSourceRetired=true;
        return Out;
    }
    return Refuse(E::Missing);
}
constexpr std::size_t GatherReceiptBytes=20*8+4;
constexpr std::size_t WorldGatherInventoryBytes=4+4*8+MemberStackBytes+MaxGatherPriorHistory*ItemHistoryBytes+MaxGatherTransactions*GatherReceiptBytes;
using WorldGatherInventoryRecord=std::array<std::uint8_t,WorldGatherInventoryBytes>;
static_assert(WorldGatherInventoryBytes<65536);
inline WorldGatherInventoryRecord EncodeWorldGatherInventory(const WorldGatherInventory& S)
{
    if(!WorldGatherDetail::Valid(S))return {};
    RecordDetail::Writer<WorldGatherInventoryBytes> W;
    W.Put(0x31474951,4);W.Put(S.World);W.Put(S.BaseRevision);W.Put(S.PriorCount);W.Put(S.ReceiptCount);
    for(auto B:EncodeMemberStack(S.Baseline))W.Put(B,1);
    for(std::size_t N=0;N<S.Prior.size();++N) {
        const auto Record=N<S.PriorCount?EncodeItemHistory(S.Prior[N]):ItemHistoryRecord{};
        for(auto B:Record)W.Put(B,1);
    }
    for(const auto& R:S.Receipts) {
        const auto& O=R.Source;const auto& I=R.Intent;
        for(auto V:{O.World,O.Revision,O.Object,O.Tree,O.Place,O.Material,O.DryMilligrams,O.WaterMilligrams,O.LengthMillimetres,O.ConditionPpm,
                    I.World,I.WorldRevision,I.Stack,I.StackRevision,I.Source,I.Item,I.History,I.Sequence,I.Actor,I.Transaction})W.Put(V);
        W.Put(O.Present,1);W.Put(O.FallenOak,1);W.Put(O.WetHabitat,1);W.Put(O.ContactVerified,1);
    }
    return W.Finish();
}
inline bool DecodeWorldGatherInventory(std::span<const std::uint8_t> Bytes,std::uint64_t World,WorldGatherInventory& Out)
{
    if(Bytes.size()!=WorldGatherInventoryBytes||!World)return false;
    RecordDetail::Reader R{Bytes};WorldGatherInventory S;
    if(R.Get(4)!=0x31474951||R.Get()!=World)return false;
    S.World=World;S.BaseRevision=R.Get();const auto Prior=R.Get(),Receipts=R.Get();
    if(Prior>S.Prior.size()||Receipts>S.Receipts.size())return false;
    S.PriorCount=std::size_t(Prior);S.ReceiptCount=std::size_t(Receipts);
    if(!DecodeMemberStack(Bytes.subspan(R.At,MemberStackBytes),World,S.Baseline))return false;
    R.At+=MemberStackBytes;
    for(std::size_t N=0;N<S.Prior.size();++N) {
        const auto Part=Bytes.subspan(R.At,ItemHistoryBytes);
        if(N<S.PriorCount){if(!DecodeItemHistory(Part,World,S.Prior[N]))return false;}
        else if(std::any_of(Part.begin(),Part.end(),[](auto B){return B!=0;}))return false;
        R.At+=ItemHistoryBytes;
    }
    for(auto& E:S.Receipts) {
        auto& O=E.Source;auto& I=E.Intent;
        O.World=R.Get();O.Revision=R.Get();O.Object=R.Get();O.Tree=R.Get();O.Place=R.Get();O.Material=R.Get();
        O.DryMilligrams=R.Get();O.WaterMilligrams=R.Get();O.LengthMillimetres=R.Get();O.ConditionPpm=R.Get();
        I.World=R.Get();I.WorldRevision=R.Get();I.Stack=R.Get();I.StackRevision=R.Get();I.Source=R.Get();
        I.Item=R.Get();I.History=R.Get();I.Sequence=R.Get();I.Actor=R.Get();I.Transaction=R.Get();
        O.Present=R.Bit();O.FallenOak=R.Bit();O.WetHabitat=R.Bit();O.ContactVerified=R.Bit();
    }
    if(!R.Finish()||R.At!=Bytes.size()||!WorldGatherDetail::Valid(S))return false;
    const auto Canonical=EncodeWorldGatherInventory(S);
    if(!std::equal(Bytes.begin(),Bytes.end(),Canonical.begin()))return false;
    Out=S;return true;
}
}
