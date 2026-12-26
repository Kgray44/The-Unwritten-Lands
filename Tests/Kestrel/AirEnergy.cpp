#include "../../Source/UnwrittenLands/Atmosphere/AirEnergy.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
using namespace Atmosphere;using Kestrel::Vec;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 const auto rig=Kestrel::Derive(Kestrel::Example(Kestrel::Archetype::Sparrow)).R;
 Vec ground{12,0,-1.7},still{},rising{0,0,2.325};
 auto f=Kestrel::Forces(rig,ground,still,1.2,{0,0,0},1.);auto a=AirPower(f.Total,ground,still);
 auto g=Kestrel::Forces(rig,ground,rising,1.2,{0,0,0},1.);auto b=AirPower(g.Total,ground,rising);
 Check(f.Valid&&g.Valid&&a.Valid&&b.Valid&&a.WindW==0&&a.RelativeW<0&&b.RelativeW<0&&b.WindW>0,"still dissipates, updraft supplies external work");
 Check(std::abs(b.NetW-b.RelativeW-b.WindW)<1e-9,"ground power decomposition");
 AirEnergyLedger l;for(int i=0;i<100;++i)Check(l.Add(b,.01),"bounded accepted integration");
 Check(std::abs(l.WindJ-b.WindW)<1e-6&&std::abs(l.NetJ-l.RelativeJ-l.WindJ)<1e-6,"accepted impulse work once");
 Check(!l.Add(b,.5)&&!AirPower({NAN,0,0},ground,rising).Valid,"invalid frame and force fail closed");
 std::printf("PASS aerodynamic work still %.2f W; updraft external %.2f W, relative %.2f W, net %.2f W\n",a.NetW,b.WindW,b.RelativeW,b.NetW);
}
