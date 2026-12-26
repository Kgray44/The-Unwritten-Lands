#include "../../Source/UnwrittenLands/Kestrel/Variometer.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){Variometer v; auto a=v.Step(.05,2.,10.);Check(!a.Valid,"first sample no derivative");
for(int i=0;i<80;++i)a=v.Step(.05,2.,10.);Check(a.Valid&&std::abs(a.ClimbMs-2.)<.01&&std::abs(a.EnergyMs-2.)<.01,"steady climb");
v.Reset();double speed=20.;v.Step(.05,2.,speed);
for(int i=0;i<40;++i){speed=std::sqrt(speed*speed-2.*Gravity*2.*.05);a=v.Step(.05,2.,speed);}Check(a.Valid&&std::abs(a.EnergyMs)<.01&&a.ClimbMs>1.9,"kinetic conversion not thermal lift");
Check(!v.Step(.5,4.,18.).Valid,"hitch has no invented compensation");Check(!v.Step(.05,NAN,18.).Valid,"invalid sensor");
const auto quiet=VarioCue(0.1,80),off=VarioCue(3.,0),up=VarioCue(1.,50),strong=VarioCue(4.,50),down=VarioCue(-2.,50);
Check(!quiet.Active&&!off.Active&&up.Active&&down.Active,"dead zone and optional cues");
Check(strong.Hz>up.Hz&&strong.IntervalS<up.IntervalS&&down.Hz<up.Hz&&up.Gain<=.12,"climb beeps, sink tone and capped gain");
std::puts("PASS variometer: steady climb, energy compensation, reset and hitch");}
