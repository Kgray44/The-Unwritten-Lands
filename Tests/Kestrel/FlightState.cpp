#include "../../Source/UnwrittenLands/Kestrel/FlightState.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    const auto R=StockRig();Session s=Equipped(1,2,3);
    Access A{true,true,true,true,true,false};
    Intent i{1,2,3,1,Command::Deploy};
    Check(Apply(s,i,A)==IntentResult::Applied && s.Mode==Phase::Opening,"fresh deliberate opening");
    Check(Apply(s,i,A)==IntentResult::Replay,"duplicate request not restart");
    Check(StepDeployment(s,R,.1,A)&&s.Open>0&&s.Open<1,"takes time");
    const auto half=s.Open;
    Check(Apply(s,i,A)==IntentResult::Replay&&s.Open==half,"retry does not reset");
    auto changed=i;changed.Action=Command::Fold;
    Check(Apply(s,changed,A)==IntentResult::Conflict,"different payload same sequence");
    auto blocked=A;blocked.Clear=false;
    Check(StepDeployment(s,R,.1,blocked)&&s.Mode==Phase::Folded&&s.Open==0,"obstruction abort");
    i.Sequence=2;
    Check(Apply(s,i,A)==IntentResult::Applied,"fresh retry allowed");
    for(int j=0;j<20;++j)Check(StepDeployment(s,R,.1,A),"bounded opening");
    Check(s.Mode==Phase::Loaded&&s.Open==1,"fully deployed");
    auto tether=A;tether.LineActive=true;
    Check(StepDeployment(s,R,.1,tether)&&s.Mode==Phase::Folded&&s.Open==0,"conflicting line relinquish");
    auto grounded=A;grounded.Airborne=false;
    i.Sequence=3;
    Check(Apply(s,i,grounded)==IntentResult::Blocked,"no grounded deploy");
    Check(Apply(s,i,A)==IntentResult::ReplayDenied,"blocked packet never opens later");
    auto invalid=i;invalid.Sequence=4;invalid.RigRevision=99;
    Check(Apply(s,invalid,A)==IntentResult::Denied,"configuration mismatch");
    const auto c=Control(R,{}, {12,0,-2}, {}, {0,1,1}, .05);
    Check(c.Bank>0 && c.Bank<.2,"rate limited roll");
    Check(std::abs(c.Pitch)<.2,"rate limited pitch");
    std::puts("PASS Kestrel authority, opening, duplicate suppression, obstruction and control rate");
}
