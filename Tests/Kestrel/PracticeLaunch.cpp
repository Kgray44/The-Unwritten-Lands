#include "../../Source/UnwrittenLands/Kestrel/PracticeLaunch.h"
#include "../../Source/UnwrittenLands/Kestrel/FlightReadout.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    LaunchLatch L;Check(!L.Armed(),"initially disarmed");L.Toggle();
    Check(L.Armed()&&!L.Advance(.1,false,true,true),"ground arm stays folded");
    L.Toggle();Check(!L.Armed(),"second press cancels");
    L.Toggle();Check(L.Advance(.1,true,true,true)&&!L.Armed(),"next clear airborne step deploys once");
    Check(!L.Advance(.1,true,true,true),"no duplicate deploy");
    L.Toggle();Check(!L.Advance(.1,true,true,false)&&L.Armed(),"first airborne clearance sample defers deployment");
    Check(L.Advance(.1,true,true,true)&&!L.Armed(),"deploy on first clear airborne frame within grace");
    L.Toggle();for(int I=0;I<6;++I)Check(!L.Advance(.1,true,true,false),"blocked air never deploys");Check(!L.Armed(),"blocked air expires bounded grace");
    Check(!L.Advance(.1,true,true,true),"expired arm cannot deploy later");
    L.Toggle();L.Advance(.1,true,true,false);Check(!L.Advance(.1,false,true,true)&&!L.Armed(),"landing cancels deferred arm");
    L.Toggle();L.Advance(.1,true,true,false);Check(!L.Advance(.3,true,true,true)&&!L.Armed(),"unsafe delta cancels deferred arm");
    L.Toggle();Check(!L.Advance(.1,false,false,true)&&!L.Armed(),"lost authority cancels");
    L.Toggle();for(int I=0;I<81;++I)L.Advance(.1,false,true,true);Check(!L.Armed(),"arm expires");
    Rig R=StockRig();R.OpenSeconds=.45;R.FoldSeconds=1.35;Check(ValidRig(R),"separate timings valid");
    Session S=Equipped(1,2,3);Access A{true,true,true,true,true,false};
    Check(Apply(S,{1,2,3,1,Command::Deploy},A)==IntentResult::Applied,"open");
    for(int I=0;I<5;++I)Check(StepDeployment(S,R,.1,A),"quick opening step");
    Check(S.Mode==Phase::Loaded&&S.Open==1,"loaded within half second");
    Check(Apply(S,{1,2,3,2,Command::Fold},A)==IntentResult::Applied,"fold");
    for(int I=0;I<5;++I)StepDeployment(S,R,.1,A);
    Check(S.Mode==Phase::Folding&&S.Open>.5,"still visibly folding after half second");
    auto Ground=A;Ground.Airborne=false;Check(StepDeployment(S,R,.1,Ground)&&S.Open==0,"physical lift stops immediately on ground");
    S=Equipped(1,2,3);Check(FlightReadout(true,S,0,false,0,0,0,true).Mode==ReadoutMode::GroundArmed,"ground latch visible");
    R.FoldSeconds=-1;Check(!ValidRig(R),"invalid close duration");
    std::puts("Practice launch latch, quick deployment, deliberate folding and no ground lift passed.");
}
