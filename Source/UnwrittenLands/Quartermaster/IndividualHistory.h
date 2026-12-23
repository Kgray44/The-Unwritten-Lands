#pragma once
#include "QuartermasterRecords.h"
#include <span>
#include <vector>
namespace Quartermaster
{
// Virtual stack is a view, never a merged identity. All member/provenance
// references resolve in the existing world owner, not an independent ledger.
// This bounded page is not a total-world history limit.
constexpr std::size_t MaxStackMembers=256,MaxHistoryInputs=16,MaxHistoryTrace=512;
struct ItemRef{
    std::uint64_t Item=0,History=0;
    bool operator==(const ItemRef&)const=default;
};
inline bool ValidRef(ItemRef R){return R.Item&&R.History;}
struct StackMember{
    ItemRef Ref{};
    bool Protected=false,Reserved=false;
    bool operator==(const StackMember&)const=default;
};
struct MemberStack{
    std::uint64_t World=0,Id=0,Revision=0,Material=0;
    std::size_t Count=0;
    std::array<StackMember,MaxStackMembers> Members{};
    bool operator==(const MemberStack&)const=default;
};
inline bool ValidMemberStack(const MemberStack& S)
{
    if(!S.World||!S.Id||!S.Revision||!S.Material||S.Count>MaxStackMembers)return false;
    for(std::size_t I=0;I<S.Count;++I){
        const auto& M=S.Members[I];
        if(!ValidRef(M.Ref)||M.Ref.Item==S.Id||(I&&M.Ref.Item<=S.Members[I-1].Ref.Item))return false;
        for(std::size_t J=0;J<I;++J)if(M.Ref.History==S.Members[J].Ref.History)return false;
    }
    for(std::size_t I=S.Count;I<MaxStackMembers;++I)if(S.Members[I]!=StackMember{})return false;
    return true;
}
struct MemberSummary{bool Valid=false;std::size_t Total=0,Available=0,Protected=0,Reserved=0;};
inline MemberSummary SummarizeMembers(const MemberStack& S,bool Visible)
{
    if(!Visible||!ValidMemberStack(S))return {};
    MemberSummary R;R.Valid=true;R.Total=S.Count;
    for(std::size_t I=0;I<S.Count;++I){
        // Reserved wins over protected for disjoint user-facing counts.
        if(S.Members[I].Reserved)++R.Reserved;
        else if(S.Members[I].Protected)++R.Protected;
        else ++R.Available;
    }
    return R;
}
struct MemberSelection{
    std::uint64_t World=0,Stack=0,Revision=0,Material=0,Seed=0;
    std::size_t Count=0;
    std::array<ItemRef,MaxHistoryInputs> Items{};
    bool operator==(const MemberSelection&)const=default;
};
inline bool ValidMemberSelection(const MemberSelection& S){
    if(!S.World||!S.Stack||!S.Revision||!S.Material||!S.Count||S.Count>S.Items.size())return false;
    for(std::size_t I=0;I<S.Count;++I)
        if(!ValidRef(S.Items[I])||S.Items[I].Item==S.Stack||(I&&S.Items[I].Item<=S.Items[I-1].Item))return false;
    for(std::size_t I=S.Count;I<S.Items.size();++I)if(S.Items[I]!=ItemRef{})return false;
    return true;
}
inline MemberSelection PickMembers(const MemberStack& S,std::span<const std::uint64_t> Ids,bool Authorized)
{
    if(!Authorized||!ValidMemberStack(S)||Ids.empty()||Ids.size()>MaxHistoryInputs)return {};
    MemberSelection R{S.World,S.Id,S.Revision,S.Material,0,Ids.size()};
    for(std::size_t I=0;I<Ids.size();++I){
        const auto It=std::find_if(S.Members.begin(),S.Members.begin()+S.Count,[&](const auto& M){return M.Ref.Item==Ids[I];});
        if(It==S.Members.begin()+S.Count||It->Protected||It->Reserved)return {};
        R.Items[I]=It->Ref;
    }
    std::sort(R.Items.begin(),R.Items.begin()+R.Count,[](auto A,auto B){return A.Item<B.Item;});
    return ValidMemberSelection(R)?R:MemberSelection{};
}
inline std::uint64_t MemberRandom(std::uint64_t& State)
{
    // Stable portable SplitMix64; game sampling only, not cryptography.
    auto Z=(State+=0x9e3779b97f4a7c15ull);
    Z=(Z^(Z>>30))*0xbf58476d1ce4e5b9ull;
    Z=(Z^(Z>>27))*0x94d049bb133111ebull;
    return Z^(Z>>31);
}
inline MemberSelection RandomMembers(const MemberStack& S,std::size_t Count,std::uint64_t Seed,bool Authorized)
{
    if(!Authorized||!ValidMemberStack(S)||!Seed||!Count||Count>MaxHistoryInputs)return {};
    std::array<std::uint64_t,MaxStackMembers> Eligible{};std::size_t N=0;
    for(std::size_t I=0;I<S.Count;++I)if(!S.Members[I].Protected&&!S.Members[I].Reserved)Eligible[N++]=S.Members[I].Ref.Item;
    if(Count>N)return {};
    auto State=Seed;
    for(std::size_t I=0;I<Count;++I){
        const auto Range=static_cast<std::uint64_t>(N-I),Threshold=(std::uint64_t(0)-Range)%Range;
        std::uint64_t R=0;bool Accepted=false;
        for(int Attempt=0;Attempt<32;++Attempt)if((R=MemberRandom(State))>=Threshold){Accepted=true;break;}
        if(!Accepted)return {};
        std::swap(Eligible[I],Eligible[I+static_cast<std::size_t>(R%Range)]);
    }
    auto Out=PickMembers(S,{Eligible.data(),Count},true);Out.Seed=Seed;return Out;
}
struct MemberConsumption{
    PackResult Status=PackResult::Invalid;MemberStack Remaining{};MemberSelection Used{};
};
inline MemberConsumption ConsumeMembers(const MemberStack& S,const MemberSelection& R,bool Authorized)
{
    const auto Refuse=[&](PackResult P){return MemberConsumption{P,S,{}};};
    if(!Authorized)return Refuse(PackResult::Denied);
    if(R.World!=S.World||R.Stack!=S.Id||R.Revision!=S.Revision||R.Material!=S.Material)return Refuse(PackResult::Stale);
    if(!ValidMemberStack(S)||!ValidMemberSelection(R)||S.Revision==UINT64_MAX)return Refuse(PackResult::Invalid);
    std::array<std::uint64_t,MaxHistoryInputs> Ids{};
    for(std::size_t I=0;I<R.Count;++I)Ids[I]=R.Items[I].Item;
    auto Expected=R.Seed?RandomMembers(S,R.Count,R.Seed,true):PickMembers(S,{Ids.data(),R.Count},true);
    if(Expected!=R)return Refuse(PackResult::Denied);
    auto Next=S;Next.Members={};Next.Count=0;++Next.Revision;
    for(std::size_t I=0;I<S.Count;++I)
        if(std::find(R.Items.begin(),R.Items.begin()+R.Count,S.Members[I].Ref)==R.Items.begin()+R.Count)
            Next.Members[Next.Count++]=S.Members[I];
    if(Next.Count+R.Count!=S.Count)return Refuse(PackResult::Invalid);
    return {PackResult::Ready,Next,R};
}
struct MemberMovePlan{PackResult Status=PackResult::Invalid;MemberStack Source{},Destination{};};
inline MemberMovePlan MoveMembers(const MemberStack& From,const MemberStack& To,
    const MemberSelection& R,std::uint64_t DestinationRevision,bool SourceAllowed,bool DestinationAllowed,bool LocalReach)
{
    const auto Refuse=[&](PackResult P){return MemberMovePlan{P,From,To};};
    if(!SourceAllowed||!DestinationAllowed||!LocalReach)return Refuse(PackResult::Denied);
    if(To.Revision!=DestinationRevision)return Refuse(PackResult::Stale);
    if(!ValidMemberStack(From)||!ValidMemberStack(To)||From.World!=To.World||From.Material!=To.Material||From.Id==To.Id||
       To.Revision==UINT64_MAX||R.Count>MaxStackMembers-To.Count)return Refuse(PackResult::Invalid);
    for(std::size_t I=0;I<From.Count&&I<MaxStackMembers;++I)
        for(std::size_t J=0;J<To.Count;++J)
            if(From.Members[I].Ref.Item==To.Members[J].Ref.Item||From.Members[I].Ref.History==To.Members[J].Ref.History)
                return Refuse(PackResult::Invalid);
    const auto Selection=ConsumeMembers(From,R,true);
    if(Selection.Status!=PackResult::Ready)return Refuse(Selection.Status);
    auto Destination=To;
    for(std::size_t I=0;I<R.Count;++I)Destination.Members[Destination.Count++]={R.Items[I],false,false};
    std::sort(Destination.Members.begin(),Destination.Members.begin()+Destination.Count,
        [](const StackMember& A,const StackMember& B){return A.Ref.Item<B.Ref.Item;});
    ++Destination.Revision;
    if(!ValidMemberStack(Destination))return Refuse(PackResult::Invalid);
    return {PackResult::Ready,Selection.Remaining,Destination};
}
enum class HistoryKind:std::uint8_t{Gathered,Crafted,Transferred,Installed,Removed,Repaired};
enum HistoryFact : std::uint64_t {KnownMass=1,KnownLength=2,KnownMoisture=4,KnownCondition=8};
struct HistoryFacts{
    std::uint64_t Known=0,MassGrams=0,LengthMm=0,MoisturePpm=0,ConditionPpm=0;
    bool operator==(const HistoryFacts&)const=default;
};
inline bool ValidHistoryFacts(const HistoryFacts& F){
    if(F.Known&~std::uint64_t(KnownMass|KnownLength|KnownMoisture|KnownCondition))return false;
    return ((F.Known&KnownMass)?F.MassGrams>0&&F.MassGrams<=1000000000:!F.MassGrams)&&
           ((F.Known&KnownLength)?F.LengthMm>0&&F.LengthMm<=1000000:!F.LengthMm)&&
           ((F.Known&KnownMoisture)?F.MoisturePpm<=2000000:!F.MoisturePpm)&&
           ((F.Known&KnownCondition)?F.ConditionPpm<=1000000:!F.ConditionPpm);
}
struct ItemHistory{
    std::uint64_t World=0,History=0,Item=0,Material=0,Sequence=0,Place=0,NaturalSource=0,Actor=0;
    HistoryKind Kind=HistoryKind::Gathered;
    std::size_t Count=0;
    std::array<ItemRef,MaxHistoryInputs> Parents{};
    HistoryFacts Facts{}; // measured at this event; absent is unknown, not zero
    std::uint64_t Context=0; // recipe, assembly or repair operation identity, when known
    bool operator==(const ItemHistory&)const=default;
};
inline bool ValidItemHistory(const ItemHistory& H){
    if(!ValidHistoryFacts(H.Facts)||!H.World||!H.History||!H.Item||!H.Material||!H.Sequence||!H.Place||!H.Actor||
       H.Count>H.Parents.size()||static_cast<unsigned>(H.Kind)>static_cast<unsigned>(HistoryKind::Repaired))return false;
    if(H.Kind==HistoryKind::Gathered){if(!H.NaturalSource||H.Count)return false;}
    else if(H.Kind==HistoryKind::Crafted){if(!H.Count||H.NaturalSource)return false;}
    else if(H.Count!=1||H.NaturalSource||H.Parents[0].Item!=H.Item||
            ((H.Kind==HistoryKind::Installed||H.Kind==HistoryKind::Removed||H.Kind==HistoryKind::Repaired)&&!H.Context))return false;
    for(std::size_t I=0;I<H.Count;++I){
        const auto P=H.Parents[I];
        if(!ValidRef(P)||P.History==H.History||(H.Kind==HistoryKind::Crafted&&P.Item==H.Item))return false;
        for(std::size_t J=0;J<I;++J)if(H.Parents[J].History==P.History||H.Parents[J].Item==P.Item)return false;
    }
    for(std::size_t I=H.Count;I<H.Parents.size();++I)if(H.Parents[I]!=ItemRef{})return false;
    return true;
}
inline ItemHistory MakeCraftHistory(std::uint64_t World,std::uint64_t History,std::uint64_t Item,
    std::uint64_t Material,std::uint64_t Sequence,std::uint64_t Place,std::uint64_t Actor,
    const MemberSelection& Used,bool ReceiptAuthorized)
{
    if(!ReceiptAuthorized||!ValidMemberSelection(Used)||Used.World!=World)return {};
    ItemHistory H{World,History,Item,Material,Sequence,Place,0,Actor,HistoryKind::Crafted,Used.Count,Used.Items};
    return ValidItemHistory(H)?H:ItemHistory{};
}
enum class HistoryStatus:std::uint8_t{Complete,Missing,Invalid,Limit,Denied};
struct HistoryTrace{HistoryStatus Status=HistoryStatus::Invalid;std::vector<ItemHistory> Events{};};
inline HistoryTrace TraceHistory(const ItemHistory& Root,std::span<const ItemHistory> Archive,bool Authorized)
{
    const auto Refuse=[](HistoryStatus S){HistoryTrace R;R.Status=S;return R;};
    if(!Authorized)return Refuse(HistoryStatus::Denied);
    if(!ValidItemHistory(Root)||Archive.size()>4096)return Refuse(HistoryStatus::Invalid);
    std::vector<const ItemHistory*> Index;Index.reserve(Archive.size());
    for(const auto& Record:Archive)if(Record.World==Root.World)Index.push_back(&Record);
    std::sort(Index.begin(),Index.end(),[](const auto* A,const auto* B){return A->History<B->History;});
    for(std::size_t I=1;I<Index.size();++I)if(Index[I-1]->History==Index[I]->History)return Refuse(HistoryStatus::Invalid);
    HistoryTrace Out;std::array<const ItemHistory*,MaxHistoryTrace> Todo{};std::size_t N=1;Todo[0]=&Root;
    for(std::size_t I=0;I<N;++I){
        const auto& H=*Todo[I];
        if(!ValidItemHistory(H))return Refuse(HistoryStatus::Invalid);
        for(std::size_t J=0;J<H.Count;++J){
            const auto Ref=H.Parents[J];
            const auto Found=std::lower_bound(Index.begin(),Index.end(),Ref.History,
                [](const ItemHistory* Candidate,std::uint64_t Id){return Candidate->History<Id;});
            if(Found==Index.end()||(*Found)->History!=Ref.History)return Refuse(HistoryStatus::Missing);
            const auto* Parent=*Found;
            if(Parent->Item!=Ref.Item||Parent->Sequence>=H.Sequence)return Refuse(HistoryStatus::Invalid);
            bool Seen=false;for(std::size_t K=0;K<N;++K)if(Todo[K]->History==Parent->History)Seen=true;
            if(!Seen){if(N==Todo.size())return Refuse(HistoryStatus::Limit);Todo[N++]=Parent;}
        }
    }
    Out.Events.reserve(N);
    for(std::size_t I=0;I<N;++I)Out.Events.push_back(*Todo[I]);
    std::sort(Out.Events.begin(),Out.Events.end(),[](const auto& A,const auto& B){
        return A.Sequence<B.Sequence||(A.Sequence==B.Sequence&&A.History<B.History);
    });
    Out.Status=HistoryStatus::Complete;return Out;
}
// Reverse the same immutable history graph: an individual material can be
// followed through crafting, installation, repair and custody after it leaves
// the virtual stack. A complete result is limited to the supplied archive.
// An incomplete or corrupt in-world archive is never represented as unused.
inline HistoryTrace TraceDescendants(std::uint64_t World,ItemRef Source,std::span<const ItemHistory> Archive,bool Authorized)
{
    const auto Refuse=[](HistoryStatus S){HistoryTrace R;R.Status=S;return R;};
    if(!Authorized)return Refuse(HistoryStatus::Denied);
    if(!World||!ValidRef(Source)||Archive.size()>4096)return Refuse(HistoryStatus::Invalid);
    std::vector<const ItemHistory*> Index;
    for(const auto& H:Archive)if(H.World==World){if(!ValidItemHistory(H))return Refuse(HistoryStatus::Invalid);Index.push_back(&H);}
    std::sort(Index.begin(),Index.end(),[](const auto* A,const auto* B){return A->History<B->History;});
    for(std::size_t I=1;I<Index.size();++I)if(Index[I-1]->History==Index[I]->History)return Refuse(HistoryStatus::Invalid);
    const auto Find=[&](std::uint64_t Id){return std::lower_bound(Index.begin(),Index.end(),Id,[](const auto* H,std::uint64_t V){return H->History<V;});};
    const auto Root=Find(Source.History);
    if(Root==Index.end()||(*Root)->History!=Source.History)return Refuse(HistoryStatus::Missing);
    if((*Root)->Item!=Source.Item)return Refuse(HistoryStatus::Invalid);
    auto Chronological=Index;
    std::sort(Chronological.begin(),Chronological.end(),[](const auto* A,const auto* B){return A->Sequence<B->Sequence||(A->Sequence==B->Sequence&&A->History<B->History);});
    std::vector<std::uint8_t> Reached(Index.size(),0);
    HistoryTrace Out;
    for(const auto* H:Chronological){
        bool Related=H->History==Source.History;
        for(std::size_t J=0;J<H->Count;++J){
            const auto Ref=H->Parents[J];const auto Parent=Find(Ref.History);
            if(Parent==Index.end()||(*Parent)->History!=Ref.History)return Refuse(HistoryStatus::Missing);
            if((*Parent)->Item!=Ref.Item||(*Parent)->Sequence>=H->Sequence)return Refuse(HistoryStatus::Invalid);
            Related=Related||Reached[static_cast<std::size_t>(Parent-Index.begin())]!=0;
        }
        if(Related){
            if(Out.Events.size()==MaxHistoryTrace)return Refuse(HistoryStatus::Limit);
            Reached[static_cast<std::size_t>(Find(H->History)-Index.begin())]=1;Out.Events.push_back(*H);
        }
    }
    Out.Status=HistoryStatus::Complete;return Out;
}
struct OriginTrace{HistoryStatus Status=HistoryStatus::Invalid;std::size_t Count=0;std::vector<ItemHistory> Origins{};};
inline OriginTrace TraceOrigins(const ItemHistory& Root,std::span<const ItemHistory> Archive,bool Authorized)
{
    const auto Trace=TraceHistory(Root,Archive,Authorized);OriginTrace Out;Out.Status=Trace.Status;
    if(Trace.Status!=HistoryStatus::Complete)return Out;
    for(const auto& H:Trace.Events)if(H.Kind==HistoryKind::Gathered)Out.Origins.push_back(H);
    Out.Count=Out.Origins.size();return Out;
}
// Versioned fixed little-endian images. Host retains durable receipts and
// checks actual live identity authorization; these codecs never grant items.
constexpr std::size_t MemberStackBytes=4+5*8+MaxStackMembers*18;
constexpr std::size_t MemberSelectionBytes=4+6*8+MaxHistoryInputs*16;
constexpr std::size_t LegacyItemHistoryBytes=4+8*8+1+8+MaxHistoryInputs*16+5*8;
constexpr std::size_t ItemHistoryBytes=LegacyItemHistoryBytes+8;
using MemberStackRecord=std::array<std::uint8_t,MemberStackBytes>;
using MemberSelectionRecord=std::array<std::uint8_t,MemberSelectionBytes>;
using ItemHistoryRecord=std::array<std::uint8_t,ItemHistoryBytes>;
inline MemberStackRecord EncodeMemberStack(const MemberStack& S){
    if(!ValidMemberStack(S))return {};
    RecordDetail::Writer<MemberStackBytes> W;W.Put(0x31534d51,4);W.Put(S.World);W.Put(S.Id);W.Put(S.Revision);W.Put(S.Material);W.Put(S.Count);
    for(const auto& M:S.Members){W.Put(M.Ref.Item);W.Put(M.Ref.History);W.Put(M.Protected,1);W.Put(M.Reserved,1);}return W.Finish();
}
inline bool DecodeMemberStack(std::span<const std::uint8_t> Bytes,std::uint64_t World,MemberStack& Out){
    if(Bytes.size()!=MemberStackBytes||!World)return false;
    RecordDetail::Reader R{Bytes};MemberStack S;
    if(R.Get(4)!=0x31534d51||R.Get()!=World)return false;
    S.World=World;S.Id=R.Get();S.Revision=R.Get();S.Material=R.Get();const auto N=R.Get();if(N>MaxStackMembers)return false;S.Count=static_cast<std::size_t>(N);
    for(auto& M:S.Members){M.Ref={R.Get(),R.Get()};M.Protected=R.Bit();M.Reserved=R.Bit();}
    if(!R.Finish()||!ValidMemberStack(S))return false;
    Out=S;return true;
}
inline MemberSelectionRecord EncodeMemberSelection(const MemberSelection& S){
    if(!ValidMemberSelection(S))return {};
    RecordDetail::Writer<MemberSelectionBytes> W;W.Put(0x31434d49,4);W.Put(S.World);W.Put(S.Stack);W.Put(S.Revision);W.Put(S.Material);W.Put(S.Seed);W.Put(S.Count);
    for(const auto P:S.Items){W.Put(P.Item);W.Put(P.History);}return W.Finish();
}
inline bool DecodeMemberSelection(std::span<const std::uint8_t> Bytes,std::uint64_t World,MemberSelection& Out){
    if(Bytes.size()!=MemberSelectionBytes||!World)return false;
    RecordDetail::Reader R{Bytes};MemberSelection S;
    if(R.Get(4)!=0x31434d49||R.Get()!=World)return false;
    S.World=World;S.Stack=R.Get();S.Revision=R.Get();S.Material=R.Get();S.Seed=R.Get();const auto N=R.Get();if(N>MaxHistoryInputs)return false;S.Count=static_cast<std::size_t>(N);
    for(auto& P:S.Items)P={R.Get(),R.Get()};
    if(!R.Finish()||!ValidMemberSelection(S))return false;
    Out=S;return true;
}
inline ItemHistoryRecord EncodeItemHistory(const ItemHistory& H){
    if(!ValidItemHistory(H))return {};
    RecordDetail::Writer<ItemHistoryBytes> W;W.Put(0x32484d51,4);W.Put(H.World);W.Put(H.History);W.Put(H.Item);W.Put(H.Material);W.Put(H.Sequence);W.Put(H.Place);W.Put(H.NaturalSource);W.Put(H.Actor);W.Put(static_cast<unsigned>(H.Kind),1);W.Put(H.Count);
    for(auto P:H.Parents){W.Put(P.Item);W.Put(P.History);}
    W.Put(H.Facts.Known);W.Put(H.Facts.MassGrams);W.Put(H.Facts.LengthMm);W.Put(H.Facts.MoisturePpm);W.Put(H.Facts.ConditionPpm);W.Put(H.Context);return W.Finish();
}
inline bool DecodeItemHistory(std::span<const std::uint8_t> Bytes,std::uint64_t World,ItemHistory& Out){
    if((Bytes.size()!=ItemHistoryBytes&&Bytes.size()!=LegacyItemHistoryBytes)||!World)return false;
    RecordDetail::Reader R{Bytes};ItemHistory H;
    const auto Magic=R.Get(4);const bool Legacy=Magic==0x31484d51&&Bytes.size()==LegacyItemHistoryBytes;
    if((!Legacy&&(Magic!=0x32484d51||Bytes.size()!=ItemHistoryBytes))||R.Get()!=World)return false;
    H.World=World;H.History=R.Get();H.Item=R.Get();H.Material=R.Get();H.Sequence=R.Get();H.Place=R.Get();H.NaturalSource=R.Get();H.Actor=R.Get();
    H.Kind=static_cast<HistoryKind>(R.Get(1));if(Legacy&&static_cast<unsigned>(H.Kind)>static_cast<unsigned>(HistoryKind::Transferred))return false;const auto N=R.Get();if(N>MaxHistoryInputs)return false;H.Count=static_cast<std::size_t>(N);
    for(auto& P:H.Parents)P={R.Get(),R.Get()};
    H.Facts={R.Get(),R.Get(),R.Get(),R.Get(),R.Get()};if(!Legacy)H.Context=R.Get();
    if(!R.Finish()||!ValidItemHistory(H))return false;
    Out=H;return true;
}
}
