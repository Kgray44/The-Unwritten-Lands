#include "../../Source/UnwrittenLands/Kestrel/FlightReadout.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto S=Equipped(1,2,1);
    Check(FlightReadout(false,S,0,false,0,0,0).Mode==ReadoutMode::Hidden,"stowed rig is hidden");
    Check(FlightReadout(true,S,0,false,99,99,99).Mode==ReadoutMode::Ground,"folded ground hints, no stale lift");
    Check(FlightReadout(true,S,0,true,99,99,99).Mode==ReadoutMode::Ready,"deploy cue in clear air");
    S.Mode=Phase::Opening;S.Open=.4;
    auto R=FlightReadout(true,S,.4,true,12,-3,200);
    Check(R.Mode==ReadoutMode::Opening&&R.Percent==40&&R.AirspeedMs==12&&R.VerticalMs==-3&&R.LiftN==200,"real opening telemetry");
    S.Mode=Phase::Loaded;S.Open=1;
    R=FlightReadout(true,S,1,true,16,-1,600);
    Check(R.Mode==ReadoutMode::Flying&&R.Percent==100&&R.LiftN==600,"fully loaded telemetry");
    const auto Dive=FlightReadout(true,S,1,true,22,-12,-100);
    Check(Dive.Mode==ReadoutMode::Flying&&Dive.LiftN==-100,"signed negative aerodynamic lift must not hide flight/stall readouts during a dive");
    S.Mode=Phase::Folding;S.Open=.5;
    Check(FlightReadout(true,S,.5,true,6,-5,200).Mode==ReadoutMode::Folding,"folding cue");
    S.Mode=Phase::Folded;S.Open=0;
    R=FlightReadout(true,S,.2,false,99,99,99);
    Check(R.Mode==ReadoutMode::Folding&&R.LiftN==0,"visual-only return does not imply continuing lift");
    Check(FlightReadout(true,S,0,false,99,99,99).LiftN==0,"ground clears stale lift");
    S.Mode=Phase::Loaded;S.Open=1;
    Check(FlightReadout(true,S,1,true,NAN,0,0).Mode==ReadoutMode::Hidden,"bad observation never drawn");
    Check(FlightReadout(true,S,1,false,16,0,600).Mode==ReadoutMode::Hidden,"inconsistent grounded loaded state hidden");
    auto rig=StockRig();auto safe=StallMargin(rig,20,1.2,0,.1,false);
    auto turn=StallMargin(rig,10,1.2,.7,.23,false),straight=StallMargin(rig,10,1.2,0,.23,false);
    Check(safe.Valid&&safe.Risk<.2&&turn.LimitMs>straight.LimitMs&&turn.Risk>=straight.Risk,"stall margin follows actual airspeed and bank load");
    Check(StallMargin(rig,25,1.2,0,.5,true).Stalled&&StallMargin(rig,25,1.2,0,.5,true).Risk==1.,"actual stall red even at high speed");
    Check(!StallMargin(rig,NAN,1.2,0,0,false).Valid,"invalid samples not drawn");
    std::puts("Flight cues: actual motion phase, active telemetry, folding and stale-data safeguards passed.");
}
