#include "../../Source/UnwrittenLands/Quartermaster/MaterialMoisture.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    MoistureState s{1,2,0,0,10000,500000,{},0};
    Check(WetMass(s)==15000,"green board wet mass");
    MoistureInterval passive{1,2,0,0,3600,120000,3600,80000,900,0,0,false};
    auto a=AdvanceMoisture(s,passive,true);
    Check(a.Status==MoistureResult::Applied && a.State.DryGrams==10000 && a.State.Ppm<500000 && a.State.Ppm>120000,"passive drying conserves dry wood");
    Check(a.State.LastEnergyJ==0 && WetMass(a.State)<WetMass(s),"mass loss water only");
    auto replay=AdvanceMoisture(a.State,passive,true);
    Check(replay.Status==MoistureResult::Replay && replay.State==a.State,"same weather interval does not advance twice");
    auto rain=passive;
    rain.Revision=1;rain.Start=3600;rain.End=7200;rain.PassivePpm=900000;
    auto b=AdvanceMoisture(a.State,rain,true);
    Check(b.Status==MoistureResult::Applied && WetMass(b.State)>WetMass(a.State),"rain adds water mass");
    auto kiln=passive;kiln.ControlSafe=true;kiln.KilnWatts=100;kiln.EnergyBudgetJ=180000;
    auto c=AdvanceMoisture(s,kiln,true);
    Check(c.Status==MoistureResult::Applied && c.State.LastEnergyJ==180000 && c.State.Ppm<a.State.Ppm,"partly powered kiln accelerates with exact allocated work");
    kiln.ControlSafe=false;
    auto lost=AdvanceMoisture(s,kiln,true);
    Check(lost.Status==MoistureResult::Applied && lost.State.Ppm==a.State.Ppm && lost.State.LastEnergyJ==0,"unsafe control falls back to passive");
    auto old=passive;old.Start=1;
    Check(AdvanceMoisture(s,old,true).Status==MoistureResult::Stale,"overlap/nonadjacent time refused");
    Check(AdvanceMoisture(s,passive,false).Status==MoistureResult::Denied,"no unauthorized update");
    std::puts("PASS Quartermaster MaterialMoisture: conserved dry mass, rain, bounded drying, energy and replay");
}
