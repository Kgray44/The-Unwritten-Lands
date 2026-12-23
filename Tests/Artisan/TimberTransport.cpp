#include "../../Source/UnwrittenLands/Artisan/TimberTransport.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    LogLoad log{40,.08,.25};
    HaulSite flat{0,.35,.25,400,500,10,true,true};
    auto a=EstimateHaul(log,flat,CarrierKind::Drag);
    Check(a.Status==HaulStatus::Ready&&a.StaticPullN>a.SteadyPullN&&a.WorkJ>0,"static and kinetic pull");
    auto hill=flat;hill.SlopeRadians=.4;
    auto b=EstimateHaul(log,hill,CarrierKind::Drag);
    Check(b.Status==HaulStatus::Ready&&b.SteadyPullN>a.SteadyPullN,"uphill costs work");
    auto down=flat;down.SlopeRadians=-.6;down.BrakeN=10;
    Check(EstimateHaul(log,down,CarrierKind::Drag).Status==HaulStatus::BrakeRequired,"downhill needs real braking");
    auto roll=EstimateHaul(log,flat,CarrierKind::Roller);
    Check(roll.Status==HaulStatus::Ready&&roll.SteadyPullN<a.SteadyPullN,"rolling assists with less resistance");
    auto blocked=flat;blocked.RouteClear=false;
    Check(EstimateHaul(log,blocked,CarrierKind::Drag).Status==HaulStatus::Blocked,"cannot teleport through obstruction");
    auto floatable=FloatLog(log,1000,.2,true);
    Check(floatable.Status==HaulStatus::Ready&&floatable.ImmersedFraction>.5&&floatable.ImmersedFraction<1,"moisture affects float fraction");
    auto wet=log;wet.WaterRatio=1.5;
    Check(FloatLog(wet,1000,.2,true).Status==HaulStatus::Sinks,"wet dense log needs raft");
    Check(FloatLog(log,1000,.2,false).Status==HaulStatus::Blocked,"real channel required");
    std::puts("PASS Artisan haul resistance, brake, traction, buoyancy and obstruction forecasts");
}
