#include "../../Source/UnwrittenLands/Atmosphere/WindAudio.h"
#include <cstdio>
#include <cstdlib>
using namespace Atmosphere;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 Check(FlightWindVoice(.2,20.,false)==.2,"ground ambience unchanged");
 Check(FlightWindVoice(0.,0.,true)==0.,"no invented wind in calm");
 const auto a=FlightWindVoice(.1,12.,true),b=FlightWindVoice(.1,24.,true);
 Check(a>.1&&b>a&&b<=.65,"actual airspeed drives bounded extra wind voice");
 Check(FlightWindVoice(.8,24.,true)==.8,"existing strong environmental voice is not doubled");
 Check(FlightWindVoice(.2,NAN,true)==.2,"invalid aerodynamic sample uses old voice");
 std::puts("PASS flight wind voice responds to actual airspeed without doubling ambience");
}
