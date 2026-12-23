#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Scenario ballistic{1,{3,0,-1},{},0,0,false};
    FlightPoint terminal{};
    unsigned seen=0;
    const auto b=Fly(StockRig(),ballistic,30,60,[&](const FlightPoint& p){terminal=p;++seen;});
    const double expected=(-1+std::sqrt(1+2*Gravity))/Gravity;
    Check(b.Valid&&b.Landed&&seen>0&&std::abs(b.Time-expected)<1e-9,"exact physical crossing, not approximate frame interpolation");
    Check(terminal.Seconds==b.Time&&terminal.Position.z==0&&terminal.Velocity==b.Velocity,"final actual contact trace");
    Check(std::abs(b.Position.x-3*b.Time)<1e-9&&b.MaxEnergyResidualJ<1e-7,"ballistic contact conserves energy");
    Scenario glide{150,{8,0,0},{},0,0,true};
    FlightPoint end{};
    const auto f=Fly(StockRig(),glide,120,60,[&](const FlightPoint& p){end=p;});
    Check(f.Valid&&f.Landed&&end.Seconds==f.Time&&end.Position==f.Position,"glider trace reaches actual contact");
    Check(end.AirWorkJ==f.AirWorkJ&&f.MaxEnergyResidualJ<.01,"partial final step included in work ledger");
    std::printf("PASS Kestrel final contact: ballistic %.6f s, glide %.5f s, work residual %.6f J\n",b.Time,f.Time,f.MaxEnergyResidualJ);
}
