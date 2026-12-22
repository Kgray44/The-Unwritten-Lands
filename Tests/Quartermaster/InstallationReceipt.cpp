#include "../../Source/UnwrittenLands/Quartermaster/InstallationReceipt.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    MemberStack s{1,20,1,70,1};s.Members[0]={{100,1000}};
    InstalledSet a{1,900,1};
    ItemHistory source{1,1000,100,70,1,3000,4000,9,HistoryKind::Gathered};
    const std::uint64_t item=100;
    InstallationOrder o{1,900,1,1,2,1100,2,5000,9};
    auto installed=InstallMember(s,a,PickMembers(s,{&item,1},true),source,o,{true,true,true,true});
    auto receipt=MakeInstallationReceipt(installed,o,77,true);
    Check(ValidInstallationReceipt(receipt),"one coherent committed image");
    const auto record=EncodeInstallationReceipt(receipt);InstallationReceipt loaded;
    Check(DecodeInstallationReceipt(record,1,loaded)&&loaded==receipt,"atomic stack/slot/event roundtrip");
    Check(ReadInstallationReceipt(loaded,installed.Stack,installed.Assembly,true,true)==InstallationReadback::Exact,"exact current receipt");
    auto changed=installed.Assembly;changed.Members[0].Ref.History=999;
    Check(ReadInstallationReceipt(loaded,installed.Stack,changed,true,true)==InstallationReadback::Conflict,"mixed history at same revision rejected");
    auto remove=o;remove.AssemblyRevision=2;remove.StackRevision=2;remove.History=1101;remove.Sequence=3;
    auto recovered=RemoveMember(installed.Stack,installed.Assembly,installed.Event,remove,{true,true,true,true});
    auto latest=MakeInstallationReceipt(recovered,remove,78,true);InstallationReceipt restored;
    Check(DecodeInstallationReceipt(EncodeInstallationReceipt(latest),1,restored)&&restored==latest,"recover receipt saved with original member");
    Check(ReadInstallationReceipt(loaded,recovered.Stack,recovered.Assembly,true,true)==InstallationReadback::Historical,"old receipt cannot restore installed state");
    Check(ReadInstallationReceipt(latest,s,a,true,true)==InstallationReadback::Conflict,"older state cannot confirm future operation");
    auto wrong=record;wrong[0]^=0xff;
    Check(!DecodeInstallationReceipt(wrong,1,loaded)&&loaded==receipt,"invalid image retains existing");
    std::puts("PASS Quartermaster coherent installation receipt and historical replay isolation");
}
