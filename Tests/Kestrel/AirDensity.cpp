#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto R=StockRig();Scenario dense{100,{8,0,0},{},0,0,true};
    auto thin=dense;thin.Density=.8;
    auto p=ComparePolar(R,dense.Density),q=ComparePolar(R,thin.Density);
    Check(p.Valid&&q.Valid&&std::abs(q.StallSpeedMs/p.StallSpeedMs-std::sqrt(1.5))<1e-9,"stall speed depends on density");
    auto d=Fly(R,dense),t=Fly(R,thin);
    Check(d.Valid&&t.Valid&&d.Landed&&t.Landed&&std::abs(d.Time-t.Time)>2,"actual trajectory uses density");
    Check(t.MaxEnergyResidualJ<.01,"energy ledger remains consistent");
    thin.Density=NAN;Check(!Fly(R,thin).Valid,"invalid density refused");
    std::printf("PASS Kestrel measured density fixture: %.3f vs %.3f s; stall %.3f vs %.3f m/s\n",d.Time,t.Time,p.StallSpeedMs,q.StallSpeedMs);
}
