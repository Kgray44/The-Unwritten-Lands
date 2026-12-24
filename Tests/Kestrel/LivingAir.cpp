#include "../../Source/UnwrittenLands/Kestrel/LivingAir.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool v,const char* why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    AirFacts A{1,2,10,{8,0,0},1,.3,0,20,.6};
    auto r=SampleAir(A,{0,0,20},true,{});
    Check(r.Valid&&r.Wind.z>0,"windward ridge rises");
    auto reverse=A;reverse.Horizontal.x=-8;
    Check(SampleAir(reverse,{0,0,20},true,{}).Wind.z<r.Wind.z,"reversed ridge loses lift");
    auto shelter=A;shelter.Exposure=.2;
    Check(SampleAir(shelter,{0,0,20},true,{}).Wind.z<r.Wind.z,"shelter reduces forcing");
    Thermal t{4,{0,0,0},{1,0,0},0,100,30,200,3};
    auto center=SampleAir(A,{10,0,50},true,{&t,1});
    auto apart=SampleAir(A,{300,0,50},true,{&t,1});
    Check(center.Valid&&center.Wind.z>apart.Wind.z,"finite rising core");
    Check(center.PrimaryThermalId==4&&center.PrimaryCenterM.x==10&&center.PrimaryAgeS==10&&center.PrimaryRadiusM==30&&!apart.PrimaryThermalId,"stable moving core identity and provenance");
    Check(!SampleAir(A,{0,0,0},false,{}).Valid,"unavailable air is explicit");
    auto c=Coverage({30,4,-10},8,1.2,1.5,80,10);
    Check(c.Valid&&c.ForwardM>=30*1.2+8&&c.TimeToGroundS==8,"descent readiness");
    std::puts("PASS Kestrel living air: wind direction, finite thermal, shelter, physical lookahead");
}
