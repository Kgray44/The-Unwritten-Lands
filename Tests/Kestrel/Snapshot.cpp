#include "../../Source/UnwrittenLands/Kestrel/Snapshot.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto R=StockRig();auto s=Equipped(1,2,3);Access a{true,true,true,true,true,false};
    Check(Apply(s,{1,2,3,8,Command::Deploy},a)==IntentResult::Applied,"open");
    Check(StepDeployment(s,R,.2,a),"partial opening");
    MovementState m{s,{.1,.05,.2},21,2.42};
    auto packet=EncodeSnapshot(m,7);
    MovementState restored;
    Check(DecodeSnapshot(packet,1,2,3,7,restored)&&restored.Equipment.Open==s.Open&&restored.Wing==m.Wing&&restored.LastFrame==21,"exact opening and attitude restored");
    Check(Apply(restored.Equipment,{1,2,3,8,Command::Deploy},a)==IntentResult::Replay,"duplicate cannot restart opening after load");
    auto bad=packet;bad[5]=999;
    Check(!DecodeSnapshot(bad,1,2,3,7,restored)&&restored.LastFrame==21,"invalid snapshot rejected transactionally");
    Check(!DecodeSnapshot(packet,1,2,4,7,restored),"refitted revision cannot restore stale flight");
    Check(!DecodeSnapshot(packet,1,2,3,8,restored),"stale air revision refused");
    auto invalid=s;invalid.Last.Action=static_cast<Command>(99);
    Check(!ValidSession(invalid),"invalid command discriminator rejected");
    std::puts("PASS Kestrel versioned opening snapshot and stale environmental identity");
}
