#include "../../Source/UnwrittenLands/Artisan/Cultivation.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Plot p{1,20,3,4,100,1200,0,0};
    GrowthInterval i{1,20,3,4,100,200,5,1600,1000};
    GrowthAccess a{true,true,true,true,true};
    auto n=Grow(p,i,a);
    Check(n.Status==GrowthStatus::Applied&&n.State.VolumeCm3==1700&&p.VolumeCm3==1200,"bounded new volume");
    Check(Grow(n.State,i,a).Status==GrowthStatus::Replay,"no repeated growth");
    auto m=i;m.VolumeLimitCm3=1800;
    Check(Grow(n.State,m,a).Status==GrowthStatus::Conflict,"changed interval reuse rejected");
    auto blocked=a;blocked.Clearance=false;
    Check(Grow(p,i,blocked).Status==GrowthStatus::Blocked,"protected path");
    NaturalSource e{1,20,3,4,1000,0,0};
    EventDelta d{1,20,3,4,1001,600};
    auto delta=Expose(e,d,true,true);
    Check(delta.Status==GrowthStatus::Applied&&delta.State.ExposedCm3==600,"finite storm exposure");
    Check(Expose(delta.State,d,true,true).Status==GrowthStatus::Replay,"storm only once");
    auto bad=d;bad.Event=1002;bad.ExposedCm3=1200;
    Check(Expose(delta.State,bad,true,true).Status!=GrowthStatus::Applied,"no double exposure beyond finite stock");
    Check(StructuralUse({true,true,false,true})==LivingSupport::Connected,"contact is not certified structure");
    std::puts("PASS Artisan AT06: bounded growth, replay-safe event exposure and structural distinction");
}
