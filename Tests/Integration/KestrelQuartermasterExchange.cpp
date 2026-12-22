// Compile with both project candidates: -I <QM>/Source/UnwrittenLands
// -I <Kestrel>/Source/UnwrittenLands. No native game or shared save required.
#include "Quartermaster/InstalledMembers.h"
#include "Kestrel/PartExchangeCustody.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto rig=Example(Archetype::Sparrow);auto replacement=rig.Parts[2];replacement.Id=80;replacement.AreaM2+=1;
    AssemblyEdit edit{1,rig.Id,rig.Revision,12,{{{3,replacement}}},1};
    MemberStack depot{1,200,1,50,1};depot.Members[0]={{80,110}};
    InstalledSet mounted{1,rig.Id,1,1,{{{3,50,{3,100}}}}};
    ItemHistory original{1,100,3,50,1,1000,1001,9,HistoryKind::Gathered};
    ItemHistory incoming{1,110,80,50,2,2000,2001,9,HistoryKind::Gathered};
    auto removed=RemoveMember(depot,mounted,original,{1,rig.Id,1,1,3,101,3,500,9},{true,true,true,true});
    Check(removed.Status==PackResult::Ready&&removed.Stack.Count==2&&removed.Assembly.Count==0,"return actual old cloth");
    const std::uint64_t Id=80;
    auto installed=InstallMember(removed.Stack,removed.Assembly,PickMembers(removed.Stack,{&Id,1},true),incoming,
        {1,rig.Id,2,2,3,111,4,500,9},{true,true,true,true});
    Check(installed.Status==PackResult::Ready&&installed.Assembly.Members[0].Ref.Item==80&&installed.Stack.Members[0].Ref.Item==3,"actual shared inventory exchange");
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
    std::puts("PASS cross-project Kestrel/Quartermaster actual exchange proposals: exact old and new provenance");
}
