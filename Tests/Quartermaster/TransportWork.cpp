#include "../../Source/UnwrittenLands/Quartermaster/TransportWork.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace Quartermaster;
static void Check(bool b,const char* W){if(!b){std::fprintf(stderr,"%s\n",W);std::exit(1);}}
int main()
{
    std::array<TramMass,2> masses{{{1,150,120,0},{2,50,0,120}}};
    TramWork frame;
    frame.Seconds=60;frame.Transmission={true,0,117720,100000,17720};
    frame.Electrical.Seconds=60;frame.Electrical.ShaftJ=82404;
    frame.Electrical.StoredChangeJ=80000;frame.Electrical.ResistiveJ=2404;
    frame.OtherUsefulJ=17596;frame.ControlSafe=true;
    auto a=AuditTramWork(masses,frame);
    Check(a.Status==WorkStatus::Balanced&&std::abs(a.GravityJ-117720)<1e-8,"100 kg net descent budget");
    auto doubleBooked=frame;doubleBooked.OtherUsefulJ=100000;
    Check(AuditTramWork(masses,doubleBooked).Status==WorkStatus::Unbalanced,"generator cannot be counted twice");
    auto stalled=masses;stalled[0].EndM=120;stalled[1].EndM=0;
    Check(AuditTramWork(stalled,frame).Status==WorkStatus::Unbalanced,"rest has no gravity power");
    auto equal=masses;equal[0].Kg=50;
    Check(AuditTramWork(equal,frame).Status==WorkStatus::Unbalanced,"equal loads no net source");
    auto full=frame;full.Transmission={true,0,0,0,0};full.Electrical={};full.Electrical.Seconds=60;
    full.OtherUsefulJ=0;full.BrakeJ=117720;
    Check(AuditTramWork(masses,full).Status==WorkStatus::Balanced,"all energy goes to qualified brake when generator unloaded");
    full.ControlSafe=false;
    Check(AuditTramWork(masses,full).Status==WorkStatus::Blocked,"unsafe control cannot qualify release");
    const std::array<Ingenuity::ShaftSpec,1> shaft{{{1,1.}}};
    const Ingenuity::Transmission drive(shaft,{});
    const std::array<Ingenuity::ShaftLoad,1> load{{{1,10.}}};
    TramWork powered;powered.Seconds=1;powered.DriveInputJ=50;powered.ControlSafe=true;
    powered.Transmission=drive.Work(5,50,load);powered.OtherUsefulJ=50;powered.Electrical.Seconds=1;
    Check(AuditTramWork(stalled,powered).Status==WorkStatus::Balanced,"real shared transmission receipt accepted");
    std::puts("PASS Quartermaster TransportWork: owner-measured energy conservation and no double credit");
}
