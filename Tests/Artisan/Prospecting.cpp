#include "../../Source/UnwrittenLands/Artisan/Prospecting.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    std::array<ReachSample,3> r{{{1,3,75,8,1000000},{2,3,34,117,1000000},{3,0,0,0,1000000}}};
    auto n=MixCatchment(r);
    Check(n.Valid && n.Available[2].SedimentGrams==109,"actual catchment mass");
    auto s=Observe(n,r,3,true,true);
    Check(s.Valid && s.Ppm>41.9 && s.Ppm<42.1,"weighted sediment clue");
    Check(!Observe(n,r,2,false,true).Valid,"unvisited exact source not disclosed");
    r[0].DeliveryPpm=500000;auto dep=MixCatchment(r);
    Check(dep.Valid&&dep.Deposited[0].SedimentGrams+dep.Available[2].SedimentGrams==109,"deposition conserves sediment");
    r[2].Downstream=1;Check(!MixCatchment(r).Valid,"cycle rejected");
    Pocket p{1,7,3,10000,800000000};
    auto x=Extract(p,{1,7,3,6000},true,true);
    Check(x.Valid&&x.Remaining.DryGrams==4000&&x.TargetUg==480000000,"finite extraction");
    Check(!Extract(x.Remaining,{1,7,3,6000},true,true).Valid,"stale extractor cannot mint");
    auto y=Separate(10000,800000000,750000);
    Check(y.Valid&&y.RecoveredTargetUg==600000000&&y.ResidueTargetUg==200000000,"target conservation");
    auto a=Bend({.5,.04,.02,10e9,100});
    auto b=Bend({.5,.04,.04,10e9,100});
    Check(a.Valid&&b.Valid&&std::abs(a.DeflectionM/b.DeflectionM-8.)<1e-8,"depth cubed");
    Check(!Bend({.5,.04,.002,10e9,10000}).Valid,"outside elastic range");
    std::puts("PASS Artisan AT04: watershed mixing, finite deposit, separation and elastic comparison");
}
