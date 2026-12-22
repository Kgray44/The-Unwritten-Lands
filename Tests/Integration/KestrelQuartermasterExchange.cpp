// Compile with both project candidates: -I <QM>/Source/UnwrittenLands
// -I <Kestrel>/Source/UnwrittenLands. No native game or shared save required.
#include "Quartermaster/InstalledMembers.h"
#include "Kestrel/PartExchangeCustody.h"
#include "Kestrel/BoundInspection.h"
#include "Kestrel/ExchangeReceipt.h"
#include "Quartermaster/InstallationReceipt.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto rig=Example(Archetype::Sparrow);auto replacement=rig.Parts[2];replacement.Id=80;replacement.AreaM2+=1;
    AssemblyEdit edit{1,rig.Id,rig.Revision,12,{{{3,replacement}}},1};
    MemberStack depot{1,200,1,50,1};depot.Members[0]={{80,110}};
    InstalledSet mounted{1,rig.Id,1,6};
    for(std::size_t I=0;I<rig.Parts.size();++I)mounted.Members[I]={I+1,50,{rig.Parts[I].Id,200+I}};
    mounted.Members[2].Ref.History=100;
    ItemHistory original{1,100,3,50,1,1000,1001,9,HistoryKind::Gathered};
    ItemHistory incoming{1,110,80,50,2,2000,2001,9,HistoryKind::Gathered};
    auto removed=RemoveMember(depot,mounted,original,{1,rig.Id,1,1,3,101,3,500,9},{true,true,true,true});
    Check(removed.Status==PackResult::Ready&&removed.Stack.Count==2&&removed.Assembly.Count==5,"return actual old cloth");
    const std::uint64_t Id=80;
    auto installed=InstallMember(removed.Stack,removed.Assembly,PickMembers(removed.Stack,{&Id,1},true),incoming,
        {1,rig.Id,2,2,3,111,4,500,9},{true,true,true,true});
    Check(installed.Status==PackResult::Ready&&installed.Assembly.Members[2].Ref.Item==80&&installed.Stack.Members[0].Ref.Item==3,"actual shared inventory exchange");
    // Fixture host verifies both exact domain proposals and creates its receipt.
    const std::array<ComponentExchangeEvidence,1> proof{{{1,rig.Id,1,12,900,PartRole::Cloth,
        {original.Item,original.History},{incoming.Item,incoming.History},{removed.Event.Item,removed.Event.History},
        {installed.Event.Item,installed.Event.History},true}}};
    auto next=BindAssemblyExchange(rig,edit,{true,true,true,true},proof);
    Check(next.Status==EditResult::Ready&&next.Next.Parts[2].Id==80,"engineering config and custody agree");
    const std::array<ItemHistory,2> origins{{original,incoming}};
    auto oldTrace=TraceOrigins(removed.Event,origins,true),newTrace=TraceOrigins(installed.Event,origins,true);
    Check(oldTrace.Status==HistoryStatus::Complete&&oldTrace.Origins[0].NaturalSource==1001&&
          newTrace.Status==HistoryStatus::Complete&&newTrace.Origins[0].NaturalSource==2001,"both parts retain their distinct origins");
    const auto engineeringReceipt=MakeExchangeReceipt(rig,edit,{true,true,true,true},proof,900);
    ExchangeReceipt reloadedExchange;
    Check(DecodeExchangeReceipt(EncodeExchangeReceipt(engineeringReceipt),1,rig.Id,reloadedExchange)&&reloadedExchange.Transaction==900,"engineering and physical proof references save as one receipt");
    const auto physicalReceipt=MakeInstallationReceipt(installed,{1,rig.Id,2,2,3,111,4,500,9},900,true);
    InstallationReceipt reloadedPhysical;
    Check(DecodeInstallationReceipt(EncodeInstallationReceipt(physicalReceipt),1,reloadedPhysical)&&
          reloadedPhysical.Transaction==reloadedExchange.Transaction,"same owner transaction receipt across domains");
    Check(ReadExchangeReceipt(reloadedExchange,next.Next,true)==ExchangeReadback::Exact&&
          ReadInstallationReceipt(reloadedPhysical,installed.Stack,installed.Assembly,true,true)==InstallationReadback::Exact,"both exact current readbacks");
    Assembly reloadedRig;InstalledSet reloadedSlots;MemberStack reloadedDepot;
    Check(DecodeAssembly(EncodeAssembly(next.Next),1,rig.Id,2,reloadedRig)&&
          DecodeInstalledSet(EncodeInstalledSet(installed.Assembly),1,reloadedSlots)&&
          DecodeMemberStack(EncodeMemberStack(installed.Stack),1,reloadedDepot),"both assembly and physical owner states persist");
    InstalledRigView view{1,rig.Id,reloadedRig.Revision,reloadedSlots.Revision};
    for(std::size_t I=0;I<reloadedSlots.Count;++I){
        const auto M=reloadedSlots.Members[I];view.Parts[I]={static_cast<PartRole>(M.Slot-1),{M.Ref.Item,M.Ref.History,1,true}};
    }
    auto checked=InspectInstalledRig(reloadedRig,view,3,1200,true);
    Check(checked.Status==BoundInspectionStatus::Ready&&checked.Inspection.Parts[2].Item==80&&checked.Inspection.Parts[2].History==111,"reloaded rig inspects actual replaced cloth");
    auto removeNew=RemoveMember(reloadedDepot,reloadedSlots,installed.Event,{1,rig.Id,3,3,3,112,5,500,9},{true,true,true,true});
    Check(removeNew.Status==PackResult::Ready,"return replacement actual member");
    auto installOriginal=InstallMember(removeNew.Stack,removeNew.Assembly,PickMembers(removeNew.Stack,std::array<std::uint64_t,1>{3},true),removed.Event,
        {1,rig.Id,4,4,3,102,6,500,9},{true,true,true,true});
    Check(installOriginal.Status==PackResult::Ready,"restore original actual cloth");
    const std::array<ComponentExchangeEvidence,1> reverse{{{1,rig.Id,2,13,901,PartRole::Cloth,
        {80,111},{3,101},{80,112},{3,102},true}}};
    AssemblyEdit revert{1,rig.Id,2,13,{{{80,rig.Parts[2]}}},1};
    auto reverted=BindAssemblyExchange(reloadedRig,revert,{true,true,true,true},reverse);
    Check(reverted.Status==EditResult::Ready&&reverted.Next.Parts[2].Id==3&&installOriginal.Assembly.Members[2].Ref.Item==3,"reversible exchange of exact physical components");
    Check(ReadExchangeReceipt(reloadedExchange,reverted.Next,true)==ExchangeReadback::Historical&&
          ReadInstallationReceipt(reloadedPhysical,installOriginal.Stack,installOriginal.Assembly,true,true)==InstallationReadback::Historical,"older receipts retain history but cannot restore old custody or rig");
    std::puts("PASS cross-project Kestrel/Quartermaster actual exchange proposals: exact old and new provenance");
}
