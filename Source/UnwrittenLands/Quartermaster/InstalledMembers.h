#pragma once
#include "IndividualHistory.h"
namespace Quartermaster
{
constexpr std::size_t MaxInstalledMembers=64;
struct InstalledMember
{
    std::uint64_t Slot=0,Material=0;
    ItemRef Ref{};
    bool operator==(const InstalledMember&)const=default;
};
struct InstalledSet
{
    std::uint64_t World=0,Assembly=0,Revision=0;
    std::size_t Count=0;
    std::array<InstalledMember,MaxInstalledMembers> Members{};
    bool operator==(const InstalledSet&)const=default;
};
inline bool ValidInstalledSet(const InstalledSet& S){
    if(!S.World||!S.Assembly||!S.Revision||S.Count>MaxInstalledMembers)return false;
    for(std::size_t I=0;I<S.Count;++I){
        const auto M=S.Members[I];
        if(!M.Slot||!M.Material||!ValidRef(M.Ref)||M.Ref.Item==S.Assembly||(I&&M.Slot<=S.Members[I-1].Slot))return false;
        for(std::size_t J=0;J<I;++J)if(S.Members[J].Ref.Item==M.Ref.Item||S.Members[J].Ref.History==M.Ref.History)return false;
    }
    for(std::size_t I=S.Count;I<MaxInstalledMembers;++I)if(S.Members[I]!=InstalledMember{})return false;
    return true;
}
struct InstallationOrder
{
    std::uint64_t World=0,Assembly=0,AssemblyRevision=0,StackRevision=0,Slot=0,History=0,Sequence=0,Place=0,Actor=0;
    HistoryFacts Observed{}; // only new observations, not copied prior facts
};
struct InstallationAccess{bool Authorized=false,Local=false,Compatible=false,HistoryFresh=false;};
struct InstallationPlan{
    PackResult Status=PackResult::Invalid;
    MemberStack Stack{};
    InstalledSet Assembly{};
    ItemHistory Event{};
};
namespace Detail{
inline PackResult ValidateInstallation(const MemberStack& S,const InstalledSet& A,const InstallationOrder& R,InstallationAccess F)
{
    if(!F.Authorized||!F.Local||!F.Compatible||!F.HistoryFresh)return PackResult::Denied;
    if(R.World!=S.World||R.World!=A.World||R.Assembly!=A.Assembly||R.AssemblyRevision!=A.Revision||
       R.StackRevision!=S.Revision)return PackResult::Stale;
    if(!ValidMemberStack(S)||!ValidInstalledSet(A)||!R.Slot||!R.History||!R.Sequence||!R.Place||!R.Actor||
       A.Revision==UINT64_MAX||S.Revision==UINT64_MAX)return PackResult::Invalid;
    // Authoritative snapshots must not depict the same physical item in two places.
    for(std::size_t I=0;I<S.Count;++I)
        for(std::size_t J=0;J<A.Count;++J)
            if(S.Members[I].Ref.Item==A.Members[J].Ref.Item||S.Members[I].Ref.History==A.Members[J].Ref.History)
                return PackResult::Invalid;
    return PackResult::Ready;
}
inline ItemHistory InstallationEvent(const ItemHistory& Prior,const InstallationOrder& R,HistoryKind Kind){
    if(!ValidItemHistory(Prior)||Prior.World!=R.World||Prior.Sequence>=R.Sequence||Prior.History==R.History)return {};
    ItemHistory H{R.World,R.History,Prior.Item,Prior.Material,R.Sequence,R.Place,0,R.Actor,Kind,1};
    H.Parents[0]={Prior.Item,Prior.History};H.Facts=R.Observed;H.Context=R.Assembly;
    return ValidItemHistory(H)?H:ItemHistory{};
}
}
inline InstallationPlan InstallMember(const MemberStack& S,const InstalledSet& A,const MemberSelection& Choice,
    const ItemHistory& Before,const InstallationOrder& R,InstallationAccess F)
{
    const auto Refuse=[&](PackResult P){return InstallationPlan{P,S,A,{}};};
    const auto V=Detail::ValidateInstallation(S,A,R,F);if(V!=PackResult::Ready)return Refuse(V);
    if(Choice.Count!=1||A.Count==MaxInstalledMembers||Before.Material!=S.Material||
       Choice.Items[0]!=ItemRef{Before.Item,Before.History}||Before.Item==A.Assembly)return Refuse(PackResult::Invalid);
    for(std::size_t I=0;I<A.Count;++I)if(A.Members[I].Slot==R.Slot||A.Members[I].Ref.History==R.History)return Refuse(PackResult::Invalid);
    for(std::size_t I=0;I<S.Count;++I)if(S.Members[I].Ref.History==R.History)return Refuse(PackResult::Invalid);
    const auto Used=ConsumeMembers(S,Choice,true);if(Used.Status!=PackResult::Ready)return Refuse(Used.Status);
    const auto E=Detail::InstallationEvent(Before,R,HistoryKind::Installed);if(!ValidItemHistory(E))return Refuse(PackResult::Invalid);
    auto Next=A;++Next.Revision;Next.Members[Next.Count++]={R.Slot,Before.Material,{E.Item,E.History}};
    std::sort(Next.Members.begin(),Next.Members.begin()+Next.Count,[](const auto& L,const auto& Q){return L.Slot<Q.Slot;});
    if(!ValidInstalledSet(Next))return Refuse(PackResult::Invalid);
    return {PackResult::Ready,Used.Remaining,Next,E};
}
inline InstallationPlan RemoveMember(const MemberStack& S,const InstalledSet& A,const ItemHistory& Before,
    const InstallationOrder& R,InstallationAccess F)
{
    const auto Refuse=[&](PackResult P){return InstallationPlan{P,S,A,{}};};
    const auto V=Detail::ValidateInstallation(S,A,R,F);if(V!=PackResult::Ready)return Refuse(V);
    if(S.Count==MaxStackMembers||Before.Material!=S.Material||Before.Item==S.Id)return Refuse(PackResult::Invalid);
    auto It=std::find_if(A.Members.begin(),A.Members.begin()+A.Count,[&](const auto& X){return X.Slot==R.Slot;});
    if(It==A.Members.begin()+A.Count||It->Material!=S.Material||It->Ref!=ItemRef{Before.Item,Before.History})
        return Refuse(PackResult::Invalid);
    for(std::size_t I=0;I<A.Count;++I)if(A.Members[I].Ref.History==R.History)return Refuse(PackResult::Invalid);
    for(std::size_t I=0;I<S.Count;++I)if(S.Members[I].Ref.History==R.History)return Refuse(PackResult::Invalid);
    const auto E=Detail::InstallationEvent(Before,R,HistoryKind::Removed);if(!ValidItemHistory(E))return Refuse(PackResult::Invalid);
    auto Next=A;auto J=static_cast<std::size_t>(It-A.Members.begin());
    for(;J+1<Next.Count;++J)Next.Members[J]=Next.Members[J+1];
    Next.Members[--Next.Count]={};++Next.Revision;
    auto Stack=S;Stack.Members[Stack.Count++]={{Before.Item,E.History},false,false};++Stack.Revision;
    std::sort(Stack.Members.begin(),Stack.Members.begin()+Stack.Count,[](const auto& L,const auto& Q){return L.Ref.Item<Q.Ref.Item;});
    if(!ValidInstalledSet(Next)||!ValidMemberStack(Stack))return Refuse(PackResult::Invalid);
    return {PackResult::Ready,Stack,Next,E};
}
constexpr std::size_t InstalledSetBytes=4+4*8+MaxInstalledMembers*32;
using InstalledSetRecord=std::array<std::uint8_t,InstalledSetBytes>;
inline InstalledSetRecord EncodeInstalledSet(const InstalledSet& S){
    if(!ValidInstalledSet(S))return {};
    RecordDetail::Writer<InstalledSetBytes> W;W.Put(0x31534e49,4);W.Put(S.World);W.Put(S.Assembly);W.Put(S.Revision);W.Put(S.Count);
    for(const auto& M:S.Members){W.Put(M.Slot);W.Put(M.Material);W.Put(M.Ref.Item);W.Put(M.Ref.History);}return W.Finish();
}
inline bool DecodeInstalledSet(std::span<const std::uint8_t> Bytes,std::uint64_t World,InstalledSet& Out){
    if(Bytes.size()!=InstalledSetBytes||!World)return false;
    RecordDetail::Reader R{Bytes};InstalledSet S;
    if(R.Get(4)!=0x31534e49||R.Get()!=World)return false;
    S.World=World;S.Assembly=R.Get();S.Revision=R.Get();const auto Count=R.Get();if(Count>MaxInstalledMembers)return false;
    S.Count=static_cast<std::size_t>(Count);
    for(auto& M:S.Members){M.Slot=R.Get();M.Material=R.Get();M.Ref={R.Get(),R.Get()};}
    if(!R.Finish()||!ValidInstalledSet(S))return false;
    Out=S;return true;
}
}
