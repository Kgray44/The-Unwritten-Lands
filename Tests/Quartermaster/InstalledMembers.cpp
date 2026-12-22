#include "../../Source/UnwrittenLands/Quartermaster/InstalledMembers.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    MemberStack S{1,20,1,70,2};S.Members[0]={{100,1000}};S.Members[1]={{101,1001}};
    InstalledSet A{1,900,1};
    ItemHistory original{1,1000,100,70,1,3000,4000,9,HistoryKind::Gathered};
    original.Facts={KnownMass|KnownLength,24,250,0,0};
    const std::uint64_t Item=100;const auto pick=PickMembers(S,{&Item,1},true);
    const InstallationAccess yes{true,true,true,true};
    InstallationOrder command{1,900,1,1,2,1100,2,5000,9};
    command.Observed=original.Facts; // fixture explicitly remeasured at installation
    auto installed=InstallMember(S,A,pick,original,command,yes);
    Check(installed.Status==PackResult::Ready&&installed.Stack.Count==1&&installed.Assembly.Count==1,"exact item installed");
    Check(installed.Assembly.Members[0].Ref==ItemRef{100,1100}&&installed.Event.Context==900,"same physical identity with new history head");
    Check(installed.Event.Facts==original.Facts,"measured properties preserved");
    Check(InstallMember(installed.Stack,installed.Assembly,pick,original,command,yes).Status==PackResult::Stale,"stale command cannot install twice");
    InstalledSet recovered;MemberStack stack;ItemHistory event;
    Check(DecodeInstalledSet(EncodeInstalledSet(installed.Assembly),1,recovered)&&recovered==installed.Assembly,"installed state persisted");
    Check(DecodeMemberStack(EncodeMemberStack(installed.Stack),1,stack)&&stack==installed.Stack,"remaining stack persisted");
    Check(DecodeItemHistory(EncodeItemHistory(installed.Event),1,event)&&event==installed.Event,"context event persisted");
    auto remove=command;remove.AssemblyRevision=2;remove.StackRevision=2;remove.History=1101;remove.Sequence=3;remove.Observed={};
    auto denied=yes;denied.Local=false;
    Check(RemoveMember(stack,recovered,event,remove,denied).Status==PackResult::Denied,"remote disassembly refused");
    auto D=RemoveMember(stack,recovered,event,remove,yes);
    Check(D.Event.Facts.Known==0,"unmeasured removal does not fabricate a new measurement");
    Check(D.Status==PackResult::Ready&&D.Assembly.Count==0&&D.Stack.Count==2&&D.Stack.Members[0].Ref==ItemRef{100,1101},"disassembly returns original member, not replacement");
    const std::array<ItemHistory,2> events{{original,event}};
    auto trace=TraceHistory(D.Event,events,true);
    Check(trace.Status==HistoryStatus::Complete&&trace.Events.size()==3&&trace.Events[0].NaturalSource==4000&&trace.Events[1].Kind==HistoryKind::Installed&&trace.Events[2].Kind==HistoryKind::Removed,"origin and assembly use preserved");
    auto legacy=EncodeItemHistory(original);legacy[3]=0x31;
    ItemHistory old;
    Check(DecodeItemHistory({legacy.data(),LegacyItemHistoryBytes},1,old)&&old==original,"old QMH1 event migrates");
    std::puts("PASS Quartermaster exact recoverable installation/disassembly and historical context");
}
