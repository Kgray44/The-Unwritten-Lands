#pragma once
#include "InstalledMembers.h"
namespace Quartermaster
{
// Optional coherent image for the Core save transaction, not a permanent
// copy of every stack on every history event. The immutable ItemHistory is
// retained independently when older transactional snapshots are compacted.
struct InstallationReceipt
{
    std::uint64_t World=0,Transaction=0,BeforeStack=0,BeforeAssembly=0,Slot=0;
    MemberStack Stack{};
    InstalledSet Assembly{};
    ItemHistory Event{};
    bool operator==(const InstallationReceipt&)const=default;
};
inline bool ValidInstallationReceipt(const InstallationReceipt& R){
    if(!R.World||!R.Transaction||!R.BeforeStack||!R.BeforeAssembly||!R.Slot||
       R.BeforeStack==UINT64_MAX||R.BeforeAssembly==UINT64_MAX||
       !ValidMemberStack(R.Stack)||!ValidInstalledSet(R.Assembly)||!ValidItemHistory(R.Event)||
       R.Stack.World!=R.World||R.Assembly.World!=R.World||R.Event.World!=R.World||
       R.Stack.Revision!=R.BeforeStack+1||R.Assembly.Revision!=R.BeforeAssembly+1||
       R.Event.Context!=R.Assembly.Assembly||R.Event.Material!=R.Stack.Material)return false;
    bool InStack=false,InSlot=false,SlotOccupied=false;
    for(std::size_t I=0;I<R.Stack.Count;++I){
        const auto C=R.Stack.Members[I];
        if(C.Ref.Item==R.Event.Item){if(C.Ref.History!=R.Event.History)return false;InStack=true;}
        for(std::size_t J=0;J<R.Assembly.Count;++J)
            if(C.Ref.Item==R.Assembly.Members[J].Ref.Item||C.Ref.History==R.Assembly.Members[J].Ref.History)return false;
    }
    for(std::size_t I=0;I<R.Assembly.Count;++I){
        const auto& C=R.Assembly.Members[I];
        if(C.Slot==R.Slot)SlotOccupied=true;
        if(C.Ref.Item==R.Event.Item){if(C.Slot!=R.Slot||C.Ref.History!=R.Event.History||C.Material!=R.Event.Material)return false;InSlot=true;}
    }
    if(R.Event.Kind==HistoryKind::Installed)return InSlot&&!InStack;
    if(R.Event.Kind==HistoryKind::Removed)return InStack&&!InSlot&&!SlotOccupied;
    return false;
}
inline InstallationReceipt MakeInstallationReceipt(const InstallationPlan& P,const InstallationOrder& O,
    std::uint64_t Transaction,bool OwnerAuthorized){
    if(!OwnerAuthorized||P.Status!=PackResult::Ready||P.Event.History!=O.History||P.Event.Sequence!=O.Sequence||
       P.Event.Actor!=O.Actor||P.Event.Place!=O.Place||P.Event.Context!=O.Assembly)return {};
    InstallationReceipt R{O.World,Transaction,O.StackRevision,O.AssemblyRevision,O.Slot,P.Stack,P.Assembly,P.Event};
    return ValidInstallationReceipt(R)?R:InstallationReceipt{};
}
constexpr std::size_t InstallationReceiptBytes=4+5*8+MemberStackBytes+InstalledSetBytes+ItemHistoryBytes;
using InstallationReceiptRecord=std::array<std::uint8_t,InstallationReceiptBytes>;
inline InstallationReceiptRecord EncodeInstallationReceipt(const InstallationReceipt& R){
    if(!ValidInstallationReceipt(R))return {};
    RecordDetail::Writer<InstallationReceiptBytes> W;
    W.Put(0x31524951,4);W.Put(R.World);W.Put(R.Transaction);W.Put(R.BeforeStack);W.Put(R.BeforeAssembly);W.Put(R.Slot);
    for(auto B:EncodeMemberStack(R.Stack))W.Put(B,1);
    for(auto B:EncodeInstalledSet(R.Assembly))W.Put(B,1);
    for(auto B:EncodeItemHistory(R.Event))W.Put(B,1);
    return W.Finish();
}
inline bool DecodeInstallationReceipt(std::span<const std::uint8_t> Data,std::uint64_t World,InstallationReceipt& Out){
    if(Data.size()!=InstallationReceiptBytes||!World)return false;
    RecordDetail::Reader Q{Data};InstallationReceipt R;
    if(Q.Get(4)!=0x31524951||Q.Get()!=World)return false;
    R.World=World;R.Transaction=Q.Get();R.BeforeStack=Q.Get();R.BeforeAssembly=Q.Get();R.Slot=Q.Get();
    if(!DecodeMemberStack(Data.subspan(Q.At,MemberStackBytes),World,R.Stack))return false;
    Q.At+=MemberStackBytes;
    if(!DecodeInstalledSet(Data.subspan(Q.At,InstalledSetBytes),World,R.Assembly))return false;
    Q.At+=InstalledSetBytes;
    if(!DecodeItemHistory(Data.subspan(Q.At,ItemHistoryBytes),World,R.Event))return false;
    Q.At+=ItemHistoryBytes;
    if(!Q.Finish()||!ValidInstallationReceipt(R))return false;
    Out=R;return true;
}
enum class InstallationReadback:std::uint8_t{Exact,Historical,Conflict,Denied,Invalid};
inline InstallationReadback ReadInstallationReceipt(const InstallationReceipt& R,const MemberStack& Stack,
    const InstalledSet& Assembly,bool ReceiptDurable,bool Authorized)
{
    if(!ReceiptDurable||!Authorized)return InstallationReadback::Denied;
    if(!ValidInstallationReceipt(R)||!ValidMemberStack(Stack)||!ValidInstalledSet(Assembly))return InstallationReadback::Invalid;
    if(Stack.World!=R.World||Assembly.World!=R.World||Stack.Id!=R.Stack.Id||Assembly.Assembly!=R.Assembly.Assembly||
       Stack.Revision<R.Stack.Revision||Assembly.Revision<R.Assembly.Revision)return InstallationReadback::Conflict;
    if((Stack.Revision==R.Stack.Revision&&Stack!=R.Stack)||(Assembly.Revision==R.Assembly.Revision&&Assembly!=R.Assembly))
        return InstallationReadback::Conflict;
    if(Stack.Revision==R.Stack.Revision&&Assembly.Revision==R.Assembly.Revision)return InstallationReadback::Exact;
    return InstallationReadback::Historical; // no writable state, no reinstallation
}
}
