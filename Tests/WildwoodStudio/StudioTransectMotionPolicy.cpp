#include "../../Source/UnwrittenLands/WildwoodStudio/StudioTransectMotionPolicy.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::TransectMotion;
int main(){
    const Event normal{.001,.001,.072,.01,1./60.,4.3,.45,false,true};assert(!Reject(normal));
    const Event actualHitch{.001,.001,2.1,.2,.54,4.3,.45,false,true};assert(!Reject(actualHitch));
    auto x=actualHitch;x.TeleportOrCorrection=true;assert(Reject(x));x=actualHitch;x.ChainM=2.1;assert(Reject(x));x=actualHitch;x.SimulationSeconds=.016;assert(Reject(x));x=actualHitch;x.Grounded=false;assert(Reject(x));x=actualHitch;x.TravelZ=5.;assert(Reject(x));
    assert(!Stationary(2.1,0.)&&Stationary(.02,.01)&&!Stationary(.01,.2));
    auto paused=normal;paused.SimulationSeconds=.54;paused.TravelM=0.;paused.TravelZ=0.;assert(!Reject(paused));
    std::puts("Owner chain, simulation hitch, teleport/vertical and stationary capture contract PASS");
}
