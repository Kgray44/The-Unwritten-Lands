#include "../../Source/UnwrittenLands/Atmosphere/Instruments.h"
#include <cstdio>
#include <cstdlib>
using namespace Atmosphere;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 Result air;air.Valid=true;air.Id={1,2,3};air.Seconds=1;air.Wind={0,6,2};air.Position={30,40,10};air.TemperatureAvailable=true;air.TemperatureC=18.;
 ApparentInstrument meter;InstrumentConfig c; c.ResponseSeconds=0.;
 auto a=meter.Observe(air,{0,2,0},c,true);
 Check(a.Valid&&a.SampleId.World==1&&a.RelativeWind.y==4&&a.SpeedMs>4.&&a.SpeedMs<4.5&&a.BearingValid&&a.TowardDegrees==90.&&a.FromDegrees==270.,"moving mount, towards versus from bearing");
 Check(a.TemperatureC&&*a.TemperatureC==18.&&!a.PressurePa&&!a.Humidity,"unavailable signals not zero readings");
 Check(!meter.Observe(air,{},c,false).Valid,"unpowered is not calm");
 air.Seconds=2;air.Wind={};a=meter.Observe(air,{},c,true);Check(a.Valid&&a.SpeedMs==0&&!a.BearingValid,"calm vane direction undefined");
 c.ResponseSeconds=1.;air.Seconds=3;air.Wind={10,0,0};a=meter.Observe(air,{},c,true);Check(a.SpeedMs>6&&a.SpeedMs<7,"time-based instrument lag");
 c.MaxSpeedMs=2.;c.ResponseSeconds=0.;air.Seconds=4;a=meter.Observe(air,{},c,true);Check(a.Clipped&&a.SpeedMs==2.,"clipping explicit");
 air.Seconds=3.;Check(!meter.Observe(air,{},c,true).Valid,"out-of-order sample rejected");
 air.Id.World=9;air.Seconds=5;air.Wind={1,0,0};a=meter.Observe(air,{},c,true);Check(a.Valid&&a.SpeedMs==1&&a.SampleId.World==9,"new world resets sensor history");
 std::puts("PASS shared air instrument: mount velocity, calm vane, lag, clipping, identity and missing data");
}
